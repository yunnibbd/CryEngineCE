// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include <mach/mach_time.h>
#include <objc/message.h>

void CDeviceTimestampGroup::Init()
{
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	if (!pDevice)
		return;
	m_sampleAtBlit = pDevice->supportsCounterSampling(MTL::CounterSamplingPointAtBlitBoundary);
	if (!m_sampleAtBlit && !pDevice->supportsCounterSampling(MTL::CounterSamplingPointAtStageBoundary))
		return;

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	const auto* pSets = pDevice->counterSets();
	for (NS::UInteger i = 0; pSets && i < pSets->count(); ++i)
	{
		const auto* pSet = pSets->object<MTL::CounterSet>(i);
		if (!pSet->name()->isEqualToString(MTL::CommonCounterSetTimestamp))
			continue;
		auto desc = NS::TransferPtr(MTL::CounterSampleBufferDescriptor::alloc()->init());
		desc->setCounterSet(pSet);
		desc->setStorageMode(MTL::StorageModeShared);
		desc->setSampleCount(kMaxTimestamps);
		m_pSamples = NS::TransferPtr(pDevice->newCounterSampleBuffer(desc.get(), nullptr));
		break;
	}
}

void CDeviceTimestampGroup::BeginMeasurement()
{
	m_count = 0;
	m_resolved = false;
	m_recording = m_pSamples && (!m_pLastCommand || m_pLastCommand->status() >= MTL::CommandBufferStatusCompleted);
	if (m_recording)
	{
		m_pLastCommand.reset();
		MTL::Timestamp cpu;
		m_clockStart = mach_absolute_time();
		NCryMetal::CDevice::GetInstance().GetMetalDevice()->sampleTimestamps(&cpu, &m_gpuStart);
	}
}

void CDeviceTimestampGroup::EndMeasurement()
{
	m_recording = false;
}

uint32 CDeviceTimestampGroup::IssueTimestamp(CDeviceCommandList* pCommandList)
{
	if (!m_recording || m_count >= kMaxTimestamps)
		return kMaxTimestamps;

	auto& command = pCommandList ? *pCommandList : GetDeviceObjectFactory().GetCoreCommandList();
	if (m_sampleAtBlit)
	{
		auto* pBlit = command.BeginBlit();
		if (!pBlit)
			return kMaxTimestamps;
		pBlit->sampleCountersInBuffer(m_pSamples.get(), m_count, true);
	}
	else
	{
		command.EndPass();
		auto* pCommand = command.GetCommandBuffer();
		if (!pCommand)
			return kMaxTimestamps;
		auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
		auto* pDesc = MTL::BlitPassDescriptor::blitPassDescriptor();
		auto* pSample = pDesc->sampleBufferAttachments()->object(0);
		pSample->setSampleBuffer(m_pSamples.get());
		pSample->setStartOfEncoderSampleIndex(m_count);
		pSample->setEndOfEncoderSampleIndex(MTL::CounterDontSample);
		auto* pBlit = pCommand->blitCommandEncoder(pDesc);
		if (!pBlit)
			return kMaxTimestamps;
		pBlit->endEncoding();
	}
	m_pLastCommand = NS::RetainPtr(command.GetCommandBuffer());
	return m_count++;
}

bool CDeviceTimestampGroup::ResolveTimestamps()
{
	if (m_resolved)
		return true;
	if (!m_count || !m_pLastCommand || m_pLastCommand->status() != MTL::CommandBufferStatusCompleted)
		return false;

	MTL::Timestamp cpu, gpu;
	const uint64 clock = mach_absolute_time();
	NCryMetal::CDevice::GetInstance().GetMetalDevice()->sampleTimestamps(&cpu, &gpu);
	if (gpu <= m_gpuStart)
		return false;

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	const auto* pData = m_pSamples->resolveCounterRange(NS::Range(0, m_count));
	if (!pData || pData->length() != m_count * sizeof(MTL::CounterResultTimestamp))
		return false;
	static const SEL bytesSelector = sel_registerName("bytes");
	const auto getBytes = reinterpret_cast<const void* (*)(const NS::Data*, SEL)>(objc_msgSend);
	memcpy(m_result.data(), getBytes(pData, bytesSelector), pData->length());

	mach_timebase_info_data_t timebase;
	mach_timebase_info(&timebase);
	const double elapsedNS = double(clock - m_clockStart) * timebase.numer / timebase.denom;
	m_tickToMS = elapsedNS / double(gpu - m_gpuStart) / 1000000.0;
	m_resolved = true;
	return true;
}

uint64 CDeviceTimestampGroup::GetTime(uint32 timestamp)
{
	return m_resolved && timestamp < m_count ? m_result[timestamp].timestamp : MTL::CounterErrorValue;
}

float CDeviceTimestampGroup::GetTimeMS(uint32 first, uint32 last)
{
	const uint64 start = GetTime(first);
	const uint64 end = GetTime(last);
	return start != MTL::CounterErrorValue && end != MTL::CounterErrorValue && end >= start ?
	       float(double(end - start) * m_tickToMS) : 0.0f;
}
