// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "Game.h"
#include "GameActions.h"

#include <CEVPlayer/IVideoPlugin.h>
#include <CryFlowGraph/IFlowBaseNode.h>
#include <CryGame/IGameFramework.h>
#include <CrySystem/File/ICryPak.h>

// Preserves the legacy GameSDK Flow Graph ABI while routing playback through
// the engine-owned CEVPlayer plug-in instead of the removed Flash USMPlayer.
class CFlowVideoPlayerNode final
	: public CFlowBaseNode<eNCT_Instanced>
	, public CEVPlayer::IVideoPlayerEventListener
	, public IActionListener
{
public:
	explicit CFlowVideoPlayerNode(SActivationInfo*)
	{
		m_pActionMapManager = gEnv->pGameFramework ? gEnv->pGameFramework->GetIActionMapManager() : nullptr;
		if (m_pActionMapManager)
			m_pActionMapManager->AddExtraActionListener(this);

		if (s_actionHandler.GetNumHandlers() == 0)
			s_actionHandler.AddHandler(g_pGame->Actions().ui_skip_video, &CFlowVideoPlayerNode::OnActionSkipVideo);
	}

	~CFlowVideoPlayerNode() override
	{
		if (m_bPlaying)
		{
			if (CEVPlayer::IVideoPlugin* const pPlugin = GetPlugin())
				pPlugin->StopVideo(CEVPlayer::EVideoType::ToMainWindow);
		}
		if (gEnv->pGameFramework && gEnv->pGameFramework->GetIActionMapManager())
			gEnv->pGameFramework->GetIActionMapManager()->RemoveExtraActionListener(this);
	}

	void GetConfiguration(SFlowNodeConfig& config) override
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void("Play", _HELP("Display a WebM video and start playback")),
			InputPortConfig_Void("Stop", _HELP("Stop playback")),
			InputPortConfig_Void("Pause", _HELP("Pause playback")),
			InputPortConfig_Void("Resume", _HELP("Resume playback")),
			InputPortConfig<int>("InstanceID", -1, _HELP("Deprecated compatibility port; CEVPlayer renders to the main viewport")),
			InputPortConfig<string>("VideoFile", _HELP("Video name from the Videos folder, without .webm"), _HELP("VideoFile"), _UICONFIG("dt=file")),
			InputPortConfig<bool>("Transparent", false, _HELP("Deprecated compatibility port")),
			InputPortConfig<bool>("Loop", false, _HELP("Loop video playback")),
			InputPortConfig<bool>("Skipable", true, _HELP("Allow the configured video-skip action")),
			InputPortConfig<int>("AudioChannel", 0, _HELP("Audio track index")),
			InputPortConfig<int>("SubtitleChannel", 0, _HELP("Deprecated compatibility port")),
			{ 0 }
		};

		static const SOutputPortConfig outputs[] = {
			OutputPortConfig_Void("OnPlay", _HELP("Triggered when playback starts")),
			OutputPortConfig<bool>("OnStop", _HELP("True on natural completion, false on stop/skip")),
			OutputPortConfig_Void("OnPause", _HELP("Triggered when playback pauses")),
			OutputPortConfig_Void("OnResume", _HELP("Triggered when playback resumes")),
			OutputPortConfig_Void("OnLooped", _HELP("Triggered when a loop starts again")),
			OutputPortConfig_Void("OnVideoNotFound", _HELP("Triggered when the WebM file does not exist")),
			{ 0 }
		};

		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("GameSDK video player backed by CEVPlayer");
		config.SetCategory(EFLN_ADVANCED);
	}

	void ProcessEvent(EFlowEvent event, SActivationInfo* pActInfo) override
	{
		if (event == eFE_Initialize)
		{
			m_activationInfo = *pActInfo;
			m_bPlaying = false;
			m_bSkipable = false;
			m_bStopRequested = false;
			m_bSkipped = false;
			m_bReceivedPlay = false;
			return;
		}
		if (event != eFE_Activate)
			return;

		m_activationInfo = *pActInfo;
		CEVPlayer::IVideoPlugin* const pPlugin = GetPlugin();
		if (pPlugin == nullptr)
		{
			CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING,
				"[Video:VideoPlayback] CEVPlayer plug-in is not loaded");
			return;
		}

		if (IsPortActive(pActInfo, eI_Play) || (m_bPlaying && IsPortActive(pActInfo, eI_VideoFile)))
		{
			string videoName = GetPortString(pActInfo, eI_VideoFile);
			NormalizeVideoName(videoName);
			if (videoName.empty() || !VideoExists(videoName))
			{
				m_bPlaying = false;
				ActivateOutput(&m_activationInfo, eO_OnStop, false);
				ActivateOutput(&m_activationInfo, eO_OnVideoNotFound, true);
				return;
			}

			m_bSkipable = GetPortBool(pActInfo, eI_Skipable);
			m_bStopRequested = false;
			m_bSkipped = false;
			m_bReceivedPlay = false;
			m_bPlaying = true;
			m_videoName = videoName;
			pPlugin->PlayVideoToMainWindow(videoName.c_str(), false,
				GetPortBool(pActInfo, eI_Loop), GetPortInt(pActInfo, eI_AudioChannel),
				m_bSkipable, true, this);
		}

		if (!m_bPlaying)
			return;
		if (IsPortActive(pActInfo, eI_Stop))
		{
			m_bStopRequested = true;
			pPlugin->StopVideo(CEVPlayer::EVideoType::ToMainWindow);
		}
		else if (IsPortActive(pActInfo, eI_Pause))
			pPlugin->PauseVideo(CEVPlayer::EVideoType::ToMainWindow);
		else if (IsPortActive(pActInfo, eI_Resume))
			pPlugin->ResumeVideo(CEVPlayer::EVideoType::ToMainWindow);

		if (IsPortActive(pActInfo, eI_Skipable))
			m_bSkipable = GetPortBool(pActInfo, eI_Skipable);
	}

	void GetMemoryUsage(ICrySizer* pSizer) const override { pSizer->Add(*this); }
	IFlowNodePtr Clone(SActivationInfo* pActInfo) override { return new CFlowVideoPlayerNode(pActInfo); }

	void OnVideoPlayerEvent(const char*, CEVPlayer::EVideoPlayerEvents event) override
	{
		if (gEnv->pSystem == nullptr || gEnv->pSystem->IsQuitting())
			return;

		switch (event)
		{
		case CEVPlayer::EVideoPlayerEvents::OnPlay:
			if (m_bReceivedPlay)
				ActivateOutput(&m_activationInfo, eO_OnLooped, true);
			else
			{
				m_bReceivedPlay = true;
				ActivateOutput(&m_activationInfo, eO_OnPlay, true);
			}
			break;
		case CEVPlayer::EVideoPlayerEvents::OnPause:
			ActivateOutput(&m_activationInfo, eO_OnPause, true);
			break;
		case CEVPlayer::EVideoPlayerEvents::OnResume:
			ActivateOutput(&m_activationInfo, eO_OnResume, true);
			break;
		case CEVPlayer::EVideoPlayerEvents::OnSkip:
			m_bSkipped = true;
			break;
		case CEVPlayer::EVideoPlayerEvents::OnStop:
			if (m_bPlaying)
			{
				m_bPlaying = false;
				ActivateOutput(&m_activationInfo, eO_OnStop, !m_bStopRequested && !m_bSkipped);
			}
			break;
		}
	}

	void OnAction(const ActionId& action, int activationMode, float value) override
	{
		s_actionHandler.Dispatch(this, 0, action, activationMode, value);
	}

	bool OnActionSkipVideo(EntityId, const ActionId&, int activationMode, float)
	{
		if (m_bPlaying && m_bSkipable && activationMode == eAAM_OnPress)
		{
			m_bSkipped = true;
			if (CEVPlayer::IVideoPlugin* const pPlugin = GetPlugin())
				pPlugin->StopVideo(CEVPlayer::EVideoType::ToMainWindow);
		}
		return false;
	}

private:
	static CEVPlayer::IVideoPlugin* GetPlugin()
	{
		return gEnv->pSystem && gEnv->pSystem->GetIPluginManager()
			? gEnv->pSystem->GetIPluginManager()->QueryPlugin<CEVPlayer::IVideoPlugin>() : nullptr;
	}

	static void NormalizeVideoName(string& videoName)
	{
		videoName.replace('\\', '/');
		while (!videoName.empty() && videoName[0] == '/')
			videoName.erase(0, 1);
		if (videoName.length() >= 7 && cry_strnicmp(videoName.c_str(), "Videos/", 7) == 0)
			videoName.erase(0, 7);
		const size_t extension = videoName.rfind(".webm");
		if (extension != string::npos && extension + 5 == videoName.length())
			videoName.erase(extension);
	}

	static bool VideoExists(const string& videoName)
	{
		const string path = string().Format("Videos/%s.webm", videoName.c_str());
		return gEnv->pCryPak && gEnv->pCryPak->IsFileExist(path.c_str());
	}

	enum EInputPorts
	{
		eI_Play = 0, eI_Stop, eI_Pause, eI_Resume, eI_InstanceID,
		eI_VideoFile, eI_Transparent, eI_Loop, eI_Skipable,
		eI_AudioChannel, eI_SubtitleChannel
	};
	enum EOutputPorts
	{
		eO_OnPlay = 0, eO_OnStop, eO_OnPause, eO_OnResume,
		eO_OnLooped, eO_OnVideoNotFound
	};

	bool m_bPlaying = false;
	bool m_bSkipable = false;
	bool m_bStopRequested = false;
	bool m_bSkipped = false;
	bool m_bReceivedPlay = false;
	string m_videoName;
	SActivationInfo m_activationInfo;
	IActionMapManager* m_pActionMapManager = nullptr;
	static TActionHandler<CFlowVideoPlayerNode> s_actionHandler;
};

TActionHandler<CFlowVideoPlayerNode> CFlowVideoPlayerNode::s_actionHandler;

REGISTER_FLOW_NODE("Video:VideoPlayback", CFlowVideoPlayerNode);
