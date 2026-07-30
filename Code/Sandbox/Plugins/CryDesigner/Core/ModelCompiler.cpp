// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "ModelCompiler.h"

#include "Core/SmoothingGroupManager.h"
#include "Core/Subdivision.h"
#include "Objects/DesignerObject.h"
#include "DesignerEditor.h"

#include <Material/Material.h>
#include <Objects/IObjectLayer.h>

namespace Designer
{

ModelCompiler::ModelCompiler(int nCompilerFlag) :
	m_nCompilerFlag(nCompilerFlag),
	m_viewDistRatio(100)
{
	m_RenderFlags = CheckFlags(eCompiler_CastShadow) ? ERF_CASTSHADOWMAPS | ERF_HAS_CASTSHADOWMAPS : 0;
	for (int shelfID = eShelf_Base; shelfID < cShelfMax; ++shelfID)
	{
		m_pStatObj[shelfID] = NULL;
		m_pRenderNode[shelfID] = NULL;
	}
}

ModelCompiler::ModelCompiler(const ModelCompiler& compiler)
{
	for (int shelfID = eShelf_Base; shelfID < cShelfMax; ++shelfID)
	{
		m_pStatObj[shelfID] = NULL;
		m_pRenderNode[shelfID] = NULL;
	}
	m_RenderFlags = compiler.m_RenderFlags;
	m_viewDistRatio = compiler.m_viewDistRatio;
	m_nCompilerFlag = compiler.m_nCompilerFlag;
}

ModelCompiler::~ModelCompiler()
{
	for (int i = eShelf_Base; i < cShelfMax; ++i)
		RemoveStatObj(static_cast<ShelfID>(i));
	DeleteAllRenderNodes();
}

IMaterial* ModelCompiler::GetMaterialFromBaseObj(CBaseObject* pObj) const
{
	IMaterial* pMaterial = NULL;
	if (pObj)
	{
		string materialName(pObj->GetMaterialName());
		CMaterial* pObjMaterial = (CMaterial*)pObj->GetMaterial();
		if (pObjMaterial)
			pMaterial = pObjMaterial->GetMatInfo();
	}
	return pMaterial;
}

void ModelCompiler::RemoveStatObj(ShelfID nShelf)
{
	if (m_pStatObj[nShelf])
	{
		m_pStatObj[nShelf]->Release();
		m_pStatObj[nShelf] = NULL;
	}
}

void ModelCompiler::CreateStatObj(ShelfID nShelf)
{
	RemoveStatObj(nShelf);
	if (!m_pStatObj[nShelf])
	{
		m_pStatObj[nShelf] = GetIEditor()->Get3DEngine()->CreateStatObj();
		m_pStatObj[nShelf]->AddRef();
	}
}

void ModelCompiler::InvalidateStatObj(IStatObj* pStatObj, bool bPhysics)
{
	if (!pStatObj)
		return;
	IIndexedMesh* pIndexedMesh = pStatObj->GetIndexedMesh();
	if (pIndexedMesh)
	{
		CMesh* pMesh = pIndexedMesh->GetMesh();
		if (!pMesh->m_pIndices)
			bPhysics = false;
	}
	pStatObj->Invalidate(bPhysics);
	int nSubObjCount = pStatObj->GetSubObjectCount();
	for (int i = 0; i < nSubObjCount; ++i)
	{
		IStatObj::SSubObject* pSubObject = pStatObj->GetSubObject(i);
		if (pSubObject && pSubObject->pStatObj)
			pSubObject->pStatObj->Invalidate(bPhysics);
	}
}

void ModelCompiler::Compile(CBaseObject* pBaseObject, Model* pModel, ShelfID shelfID, bool bUpdateOnlyRenderNode)
{
	MODEL_SHELF_RECONSTRUCTOR(pModel);

	int nSubdivisionLevel = pModel->GetSubdivisionLevel();
	if (nSubdivisionLevel == 0)
	{
		if (shelfID == eShelf_Any)
		{
			for (int i = eShelf_Base; i < cShelfMax; ++i)
			{
				pModel->SetShelf(static_cast<ShelfID>(i));
				if (!bUpdateOnlyRenderNode)
					UpdateMesh(pBaseObject, pModel, static_cast<ShelfID>(i));
				UpdateRenderNode(pBaseObject, static_cast<ShelfID>(i));
			}
		}
		else
		{
			pModel->SetShelf(shelfID);
			if (!bUpdateOnlyRenderNode)
				UpdateMesh(pBaseObject, pModel, shelfID);
			UpdateRenderNode(pBaseObject, shelfID);
		}
		pModel->SetSubdivisionResult(NULL);
	}
	else
	{
		if (!bUpdateOnlyRenderNode)
		{
			CreateStatObj(eShelf_Base);

			Subdivision subdivisionModifier;
			SubdivisionContext sc = subdivisionModifier.CreateSubdividedMesh(pModel, nSubdivisionLevel);

			bool bDisplayBackface = pModel->GetFlag() & eModelFlag_DisplayBackFace;
			IMaterial* pMaterial = GetMaterialFromBaseObj(pBaseObject);

			std::vector<FlexibleMeshPtr> meshes;
			sc.fullPatches->CreateMeshFaces(meshes, bDisplayBackface, pModel->IsSmoothingSurfaceForSubdividedMeshEnabled());

			pModel->SetSubdivisionResult(sc.fullPatches);

			if (meshes.size() == 1)
			{
				IIndexedMesh* pMesh = m_pStatObj[0]->GetIndexedMesh();
				meshes[0]->FillIndexedMesh(pMesh);
				m_pStatObj[0]->SetMaterial(pMaterial);
				pMesh->Optimize();
				InvalidateStatObj(m_pStatObj[0], CheckFlags(eCompiler_Physicalize));
			}
			else
			{
				for (int i = 0, iSubObjCount(meshes.size()); i < iSubObjCount; ++i)
					m_pStatObj[0]->AddSubObject(GetIEditor()->Get3DEngine()->CreateStatObj());

				for (int i = 0, iSubObjCount(m_pStatObj[0]->GetSubObjectCount()); i < iSubObjCount; ++i)
				{
					IStatObj* pSubObj = m_pStatObj[0]->GetSubObject(i)->pStatObj;
					pSubObj->SetMaterial(pMaterial);
					IIndexedMesh* pMesh = pSubObj->GetIndexedMesh();
					meshes[i]->FillIndexedMesh(pMesh);
					pMesh->Optimize();
					InvalidateStatObj(pSubObj, CheckFlags(eCompiler_Physicalize));
					pSubObj->m_eStreamingStatus = ecss_Ready;
				}

				AABB aabb = pModel->GetBoundBox();
				m_pStatObj[0]->SetBBoxMin(aabb.min);
				m_pStatObj[0]->SetBBoxMax(aabb.max);
			}
		}
		UpdateRenderNode(pBaseObject, eShelf_Base);
	}
}

bool ModelCompiler::UpdateMesh(CBaseObject* pBaseObject, Model* pModel, ShelfID nShelf)
{
	if (pModel == NULL)
		return false;

	if (!pModel->HasClosedPolygon(nShelf))
	{
		RemoveStatObj(nShelf);
		DeleteRenderNode(nShelf);
		pBaseObject->GetLayer()->SetModified(true);
		return true;
	}

	CreateStatObj(nShelf);

	IMaterial* pMaterial = GetMaterialFromBaseObj(pBaseObject);

	bool bCreateBackFaces = pModel->GetFlag() & eModelFlag_DisplayBackFace;

	m_pStatObj[nShelf]->m_eStreamingStatus = ecss_Ready;
	int nStatObjFlag = m_pStatObj[nShelf]->GetFlags();
	m_pStatObj[nShelf]->SetFlags(nStatObjFlag & (~STATIC_OBJECT_COMPOUND));
	m_pStatObj[nShelf]->SetMaterial(pMaterial);

	IIndexedMesh* pMesh = m_pStatObj[nShelf]->GetIndexedMesh();

	CreateIndexdMesh(pModel, pMesh, bCreateBackFaces);
	pMesh->Optimize();

	InvalidateStatObj(m_pStatObj[nShelf], CheckFlags(eCompiler_Physicalize));
	m_pStatObj[nShelf]->m_eStreamingStatus = ecss_Ready;
	pBaseObject->GetLayer()->SetModified(true);

	return true;
}

bool ModelCompiler::CreateIndexdMesh(Model* pModel, IIndexedMesh* pMesh, bool bCreateBackFaces)
{
	if (!pModel)
		return false;

	FlexibleMesh mesh;

	SmoothingGroupManager* pSmoothingGroupMgr = pModel->GetSmoothingGroupMgr();
	for (int i = 0, iPolygonCount(pModel->GetPolygonCount()); i < iPolygonCount; ++i)
	{
		PolygonPtr pPolygon = pModel->GetPolygon(i);
		if (pSmoothingGroupMgr->GetSmoothingGroupID(pPolygon) ||
		    pPolygon->CheckFlags(ePolyFlag_Hidden))
		{
			continue;
		}
		mesh.Join(*pPolygon->GetTriangles(bCreateBackFaces));
	}

	std::vector<std::pair<string, SmoothingGroupPtr>> smoothingGroupList = pSmoothingGroupMgr->GetSmoothingGroupList();
	for (int i = 0, iSmoothingGroupCount(smoothingGroupList.size()); i < iSmoothingGroupCount; ++i)
	{
		SmoothingGroupPtr pSmoothingGroup = smoothingGroupList[i].second;
		mesh.Join(pSmoothingGroup->GetFlexibleMesh(pModel, bCreateBackFaces));
	}

	if (mesh.IsValid())
	{
		mesh.FillIndexedMesh(pMesh);
	}
	else
	{
		pMesh->FreeStreams();
		return false;
	}

	return true;
}

void ModelCompiler::SetStaticObjFlags(int nStaticObjFlag)
{
	if (!m_pStatObj[0])
		CreateStatObj(eShelf_Base);
	m_pStatObj[0]->SetFlags(nStaticObjFlag);
}

int ModelCompiler::GetStaticObjFlags()
{
	if (!m_pStatObj[0])
		CreateStatObj(eShelf_Base);
	return m_pStatObj[0]->GetFlags();
}

void ModelCompiler::SetSelected(bool bSelect)
{
	for (int shelfID = 0; shelfID < cShelfMax; ++shelfID)
	{
		if (m_pRenderNode[shelfID])
		{
			if (bSelect)
				m_RenderFlags |= ERF_SELECTED;
			else
				m_RenderFlags &= ~ERF_SELECTED;

			m_pRenderNode[shelfID]->SetRndFlags(ERF_SELECTED, bSelect);
		}
	}
}

void ModelCompiler::DeleteAllRenderNodes()
{
	for (int shelfID = 0; shelfID < cShelfMax; ++shelfID)
		DeleteRenderNode(static_cast<ShelfID>(shelfID));
}

void ModelCompiler::UpdateHighlightPassState(bool bSelected, bool bHighlighted)
{
	DesignerEditor* pDesigner = GetDesigner();
	// disable highlights while editing
	if (pDesigner && pDesigner->GetCurrentTool())
	{
		bSelected = bHighlighted = false;
	}

	for (int shelfID = 0; shelfID < cShelfMax; ++shelfID)
	{
		if (m_pRenderNode[shelfID])
		{
			m_pRenderNode[shelfID]->SetEditorObjectInfo(bSelected, bHighlighted);
		}
	}
}

void ModelCompiler::DeleteRenderNode(ShelfID shelfID)
{
	if (m_pRenderNode[shelfID])
	{
		GetIEditor()->Get3DEngine()->DeleteRenderNode(m_pRenderNode[shelfID]);
		m_pRenderNode[shelfID] = NULL;
	}
}

void ModelCompiler::UpdateRenderNode(CBaseObject* pBaseObject, ShelfID nShelf)
{
	if (m_pStatObj[nShelf] == NULL)
	{
		DeleteRenderNode(nShelf);
		return;
	}

	if (!m_pRenderNode[nShelf])
	{
		m_pRenderNode[nShelf] = GetIEditor()->Get3DEngine()->CreateRenderNode(eERType_Brush);
		if (pBaseObject)
		{
			m_pRenderNode[nShelf]->SetEditorObjectId(pBaseObject->GetId().hipart >> 32);
		}
	}

	uint64 renderFlags = m_RenderFlags;

	m_pRenderNode[nShelf]->SetRndFlags(renderFlags);
	m_pRenderNode[nShelf]->SetViewDistRatio(m_viewDistRatio);
	m_pRenderNode[nShelf]->SetMinSpec(pBaseObject->GetMinSpec());
	m_pRenderNode[nShelf]->SetMaterialLayers(pBaseObject->GetMaterialLayersMask());

	if (pBaseObject && dynamic_cast<const DesignerObject*>(pBaseObject))
	{
		string generatedFilename;
		static_cast<DesignerObject*>(pBaseObject)->GenerateGameFilename(generatedFilename);
		m_pStatObj[nShelf]->SetFilePath(generatedFilename);
	}

	m_pStatObj[nShelf]->SetMaterial(GetMaterialFromBaseObj(pBaseObject));
	m_pRenderNode[nShelf]->SetEntityStatObj(m_pStatObj[nShelf], &pBaseObject->GetWorldTM());
	m_pRenderNode[nShelf]->SetMaterial(m_pStatObj[nShelf]->GetMaterial());

	if (m_pRenderNode[nShelf])
	{
		if (CheckFlags(eCompiler_Physicalize))
			m_pRenderNode[nShelf]->Physicalize();
		else
			m_pRenderNode[nShelf]->Dephysicalize();
	}
}

bool ModelCompiler::GetIStatObj(_smart_ptr<IStatObj>* pOutStatObj)
{
	if (!m_pStatObj[0])
		return false;

	if (pOutStatObj)
		*pOutStatObj = m_pStatObj[0];

	return IsValid();
}

void ModelCompiler::SaveToCgf(const char* filename)
{
	_smart_ptr<IStatObj> pObj;
	if (GetIStatObj(&pObj))
		pObj->SaveToCGF(filename, NULL, true);
}

bool ModelCompiler::SaveMesh(int nVersion, std::vector<char>& buffer, CBaseObject* pObj, Model* pModel)
{
	if (!m_pStatObj[0])
		return false;

	int32 nSubObjectCount = (int32)m_pStatObj[0]->GetSubObjectCount();

	std::vector<IStatObj*> pStatObjs;
	if (nSubObjectCount == 0)
	{
		pStatObjs.push_back(m_pStatObj[0]);
	}
	else if (nSubObjectCount > 0)
	{
		for (int i = 0; i < nSubObjectCount; ++i)
			pStatObjs.push_back(m_pStatObj[0]->GetSubObject(i)->pStatObj);
	}

	Write2Buffer(buffer, &nSubObjectCount, sizeof(int32));

	if (nVersion == 2)
	{
		int32 nStaticObjFlags = (int32)m_pStatObj[0]->GetFlags();
		Write2Buffer(buffer, &nStaticObjFlags, sizeof(int32));
	}

	for (int k = 0, iStatObjCount(pStatObjs.size()); k < iStatObjCount; ++k)
	{
		IIndexedMesh* pMesh = pStatObjs[k]->GetIndexedMesh();
		if (!pMesh)
			return false;
		int nIndexCount = pMesh->GetIndexCount();
		vtx_idx* const indices = pMesh->GetMesh()->GetStreamPtr<vtx_idx>(CMesh::INDICES);
		if (nIndexCount == 0 || indices == 0)
		{
			pMesh->Optimize();
			break;
		}
	}

	for (int k = 0, iStatObjCount(pStatObjs.size()); k < iStatObjCount; ++k)
	{
		IIndexedMesh* pMesh = pStatObjs[k]->GetIndexedMesh();
		if (!pMesh)
			return false;

		int32 nPositionCount = (int32)pMesh->GetVertexCount();
		int32 nTexCoordCount = (int32)pMesh->GetTexCoordCount();
		int32 nFaceCount = (int32)pMesh->GetFaceCount();
		int32 nTangentCount = (int32)pMesh->GetTangentCount();
		int32 nSubsetCount = (int32)pMesh->GetSubSetCount();
		int32 nIndexCount = (int32)pMesh->GetIndexCount();

		Write2Buffer(buffer, &nPositionCount, sizeof(int32));
		Write2Buffer(buffer, &nTexCoordCount, sizeof(int32));
		if (nVersion == 0)
		{
			Write2Buffer(buffer, &nFaceCount, sizeof(int32));
		}
		else if (nVersion >= 1)
		{
			if (sizeof(vtx_idx) == sizeof(uint16) && nIndexCount >= 0xFFFFFFFF)
				return false;
			Write2Buffer(buffer, &nIndexCount, sizeof(int32));
			Write2Buffer(buffer, &nTangentCount, sizeof(int32));
		}
		Write2Buffer(buffer, &nSubsetCount, sizeof(int32));

		Vec3* const positions = pMesh->GetMesh()->GetStreamPtr<Vec3>(CMesh::POSITIONS);
		Vec3* const normals = pMesh->GetMesh()->GetStreamPtr<Vec3>(CMesh::NORMALS);
		SMeshTexCoord* const texcoords = pMesh->GetMesh()->GetStreamPtr<SMeshTexCoord>(CMesh::TEXCOORDS);
		SMeshFace* faces = pMesh->GetMesh()->GetStreamPtr<SMeshFace>(CMesh::FACES);
		if (nVersion == 0 && (nFaceCount == 0 || faces == NULL))
		{
			pMesh->RestoreFacesFromIndices();
			faces = pMesh->GetMesh()->GetStreamPtr<SMeshFace>(CMesh::FACES);
			nFaceCount = pMesh->GetFaceCount();
		}
		vtx_idx* const indices = pMesh->GetMesh()->GetStreamPtr<vtx_idx>(CMesh::INDICES);
		uint16* const indices16 = nVersion >= 1 ? (sizeof(vtx_idx) == sizeof(uint16) ? (uint16*)indices : new uint16[nIndexCount]) : NULL;
		if (nVersion >= 1 && (uint16*)indices != indices16)
		{
			for (int i = 0; i < nIndexCount; ++i)
				indices16[i] = (uint16)indices[i];
		}

		Write2Buffer(buffer, positions, sizeof(Vec3) * nPositionCount);
		Write2Buffer(buffer, normals, sizeof(Vec3) * nPositionCount);
		Write2Buffer(buffer, texcoords, sizeof(SMeshTexCoord) * nTexCoordCount);
		if (nVersion == 0)
		{
			for (int i = 0; i < nSubsetCount; ++i)
			{
				const SMeshSubset& subset = pMesh->GetSubSet(i);
				for (int k = 0; k < subset.nNumIndices / 3; ++k)
					faces[(subset.nFirstIndexId / 3) + k].nSubset = i;
			}
			Write2Buffer(buffer, faces, sizeof(SMeshFace) * nFaceCount);
		}
		else if (nVersion >= 1)
		{
			Write2Buffer(buffer, indices16, sizeof(uint16) * nIndexCount);
			if (nTangentCount > 0)
			{
				SMeshTangents* tangents = pMesh->GetMesh()->GetStreamPtr<SMeshTangents>(CMesh::TANGENTS);
				Write2Buffer(buffer, tangents, sizeof(SMeshTangents) * nTangentCount);
			}
		}
		// optimization for designer bbox loading, turn off for now
#if 0
		if (nVersion >= 3)
		{
			Vec3 bbmin = pMesh->GetBBox().min;
			Vec3 bbmax = pMesh->GetBBox().max;

			Write2Buffer(buffer, &bbmin, sizeof(Vec3));
			Write2Buffer(buffer, &bbmax, sizeof(Vec3));
		}
#endif
		for (int i = 0; i < nSubsetCount; ++i)
		{
			const SMeshSubset& subset = pMesh->GetSubSet(i);
			Write2Buffer(buffer, &subset.vCenter, sizeof(Vec3));
			Write2Buffer(buffer, &subset.fRadius, sizeof(float));
			Write2Buffer(buffer, &subset.fTexelDensity, sizeof(float));

			int32 nFirstIndexId = (int32)subset.nFirstIndexId;
			int32 nNumIndices = (int32)subset.nNumIndices;
			int32 nFirstVertId = (int32)subset.nFirstVertId;
			int32 nNumVerts = (int32)subset.nNumVerts;
			int32 nMatID = (int32)subset.nMatID;
			int32 nMatFlags = (int32)subset.nMatFlags;
			int32 nPhysicalizeType = (int32)subset.nPhysicalizeType;

			Write2Buffer(buffer, &nFirstIndexId, sizeof(int32));
			Write2Buffer(buffer, &nNumIndices, sizeof(int32));
			Write2Buffer(buffer, &nFirstVertId, sizeof(int32));
			Write2Buffer(buffer, &nNumVerts, sizeof(int32));
			Write2Buffer(buffer, &nMatID, sizeof(int32));
			Write2Buffer(buffer, &nMatFlags, sizeof(int32));
			Write2Buffer(buffer, &nPhysicalizeType, sizeof(int32));
		}

		if (indices16 && (uint16*)indices != indices16)
			delete[] indices16;
	}

	return true;
}

bool ModelCompiler::LoadMesh(int nVersion, std::vector<char>& buffer, CBaseObject* pObj, Model* pModel)
{
	IStatObj* pStatObj = GetIEditor()->Get3DEngine()->LoadDesignerObject(nVersion, &buffer[0], buffer.size());
	if (pStatObj)
	{
		RemoveStatObj(eShelf_Base);
		pStatObj->AddRef();
		m_pStatObj[0] = pStatObj;

		IMaterial* pMaterial = GetMaterialFromBaseObj(pObj);
		m_pStatObj[0]->SetMaterial(pMaterial);
		m_pStatObj[0]->m_eStreamingStatus = ecss_Ready;
		UpdateRenderNode(pObj, eShelf_Base);
		return true;
	}
	return false;
}

bool ModelCompiler::IsValid() const
{
	return m_pStatObj[0] || m_pStatObj[1];
}
};
