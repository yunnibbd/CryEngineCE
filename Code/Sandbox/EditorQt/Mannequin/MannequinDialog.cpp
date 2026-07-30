// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannequinDialog.h"

#include "Mannequin/FragmentTrack.h"
#include "Mannequin/Helper/MannequinFileChangeWriter.h"
#include "Mannequin/MannAnimDBEditorDialog.h"
#include "Mannequin/MannContextEditorDialog.h"
#include "Mannequin/MannequinModelViewport.h"
#include "Mannequin/MannPreferences.h"
#include "Mannequin/MannTagDefEditorDialog.h"
#include "Objects/EntityObject.h"
#include "Objects/ObjectLoader.h"
#include "GameEngine.h"

#include <IObjectManager.h>
#include <PathUtils.h>
#include <QT/Widgets/QWaitProgress.h>
#include <QT/Widgets/QVarBlockPropertyTree.h>
#include <Util/FileUtil.h>
#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSplitter>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <CryGame/IGameFramework.h>
#include <CrySystem/ConsoleRegistration.h>

#define MANNEQUIN_EDITOR_VERSION   "1.00"
#define MANNEQUIN_EDITOR_TOOL_NAME "Mannequin Editor"
#define MANNEQUIN_LAYOUT_SECTION   _T("MannequinLayout")

const int CMannequinDialog::s_minPanelSize = 5;
static const char* kMannequin_setkeyproperty = "e_mannequin_setkeyproperty";

namespace
{
	constexpr int kMannequinQtLayoutVersion = 2;

	QWidget* CreateTabbedPane(QTabWidget* pTabs)
	{
		pTabs->setObjectName(QStringLiteral("MannequinDockTabs"));
		pTabs->setTabPosition(QTabWidget::South);
		pTabs->setDocumentMode(true);
		pTabs->tabBar()->setExpanding(false);
		pTabs->setStyleSheet(QStringLiteral(
			"QTabWidget#MannequinDockTabs::pane { border: 1px solid rgb(24, 24, 24); }"
			"QTabWidget#MannequinDockTabs QTabBar::tab {"
			" background: rgb(78, 78, 78); color: rgb(225, 225, 225);"
			" border: 1px solid rgb(105, 105, 105); padding: 2px 8px; min-height: 17px; }"
			"QTabWidget#MannequinDockTabs QTabBar::tab:selected { background: rgb(94, 94, 94); color: white; }"));

		auto* pContainer = new QFrame;
		pContainer->setFrameShape(QFrame::NoFrame);
		auto* pLayout = new QVBoxLayout(pContainer);
		pLayout->setContentsMargins(0, 0, 0, 0);
		pLayout->setSpacing(0);

		auto* pTitleBar = new QWidget(pContainer);
		pTitleBar->setFixedHeight(27);
		pTitleBar->setStyleSheet(QStringLiteral(
			"background-color: rgb(51, 51, 51); border-top: 1px solid rgb(91, 91, 91);"
			"border-bottom: 1px solid rgb(28, 28, 28);"));
		auto* pTitleLayout = new QHBoxLayout(pTitleBar);
		pTitleLayout->setContentsMargins(5, 0, 5, 0);
		pTitleLayout->setSpacing(4);
		auto* pGrip = new QLabel(QStringLiteral("⋮"), pTitleBar);
		pGrip->setFixedWidth(5);
		pGrip->setStyleSheet(QStringLiteral("color: rgb(150, 150, 150); border: none; background: transparent;"));
		pTitleLayout->addWidget(pGrip);
		auto* pTitle = new QLabel(pTitleBar);
		pTitle->setStyleSheet(QStringLiteral("color: white; border: none; background: transparent;"));
		pTitleLayout->addWidget(pTitle, 1);

		auto updateTitle = [pTabs, pTitle](int index)
		{
			pTitle->setText(index >= 0 ? pTabs->tabText(index) : QString());
		};
		QObject::connect(pTabs, &QTabWidget::currentChanged, pTitle, updateTitle);
		updateTitle(pTabs->currentIndex());

		pLayout->addWidget(pTitleBar);
		pLayout->addWidget(pTabs, 1);
		return pContainer;
	}

	void SetMannequinDialogKeyPropertyCmd(IConsoleCmdArgs* pArgs)
	{
		if (pArgs->GetArgCount() < 3)
		{
			return;
		}

		const char* propertyName = pArgs->GetArg(1);
		const char* propertyValue = pArgs->GetArg(2);

		CMannequinDialog* pMannequinDialog = CMannequinDialog::GetCurrentInstance();

		assert(pMannequinDialog != NULL);
		pMannequinDialog->SetKeyProperty(propertyName, propertyValue);
	}

	//! A simple RAII helper class to avoid issues occurring from Qt -> MFC -> Qt-Dialogs
	//! Before calling Qt-Dialogs from MFC, focus is taken from the actual Qt-Window (containing MFC-Widgets).
	//! Thus, all actual states of the window are preserved and messing up with MFC is avoided.
	//! This is only a temporary solution and only needed, as long as Mannequin is powered by MFC.
	class HelperQtWindowSetInactiveRAII
	{
	public:
		HelperQtWindowSetInactiveRAII() : m_pActiveWindow(QApplication::activeWindow())
		{
			QApplication::setActiveWindow(nullptr);
		}

		~HelperQtWindowSetInactiveRAII()
		{
			if (m_pActiveWindow)
			{
				QApplication::setActiveWindow(m_pActiveWindow);
			}
		}
	private:
		QWidget* m_pActiveWindow;
	};
}

REGISTER_VIEWPANE_FACTORY(CMannequinDialog, MANNEQUIN_EDITOR_TOOL_NAME, "Animation", true)

CMannequinDialog * CMannequinDialog::s_pMannequinDialog = NULL;

CMannequinDialog::CMannequinDialog(QWidget* pParent)
	: CDockableEditor(pParent)
	, m_pFileChangeWriter(new CMannequinFileChangeWriter())
	, m_LayoutFromXML()
{
	s_pMannequinDialog = this;
	m_wndErrorReport = new CMannErrorReportDialog(this);

	GetIEditorImpl()->RegisterNotifyListener(this);
	BuildInterface();

	REGISTER_COMMAND(kMannequin_setkeyproperty, (ConsoleCommandFunc)SetMannequinDialogKeyPropertyCmd, VF_CHEAT, "");
}

CMannequinDialog::~CMannequinDialog()
{
	SaveLayoutToXML();
	GetISystem()->GetIConsole()->RemoveCommand(kMannequin_setkeyproperty);

	s_pMannequinDialog = nullptr;
	GetIEditorImpl()->UnregisterNotifyListener(this);

	ClearContextEntities();
	ClearContextViewData();

}

bool CMannequinDialog::LoadPreviewFile(const char* filename, XmlNodeRef& xmlSequenceNode)
{
	XmlNodeRef xmlData = GetISystem()->LoadXmlFromFile(filename);
	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();

	m_wndErrorReport->Clear();

	if (xmlData && (strcmp(xmlData->getTag(), "MannequinPreview") == 0))
	{
		XmlNodeRef xmlControllerDef = xmlData->findChild("controllerDef");
		if (!xmlControllerDef)
		{
			CryLog("[CMannequinDialog::LoadPreviewFile] <ControllerDef> missing in %s", filename);
			return false;
		}
		XmlNodeRef xmlContexts = xmlData->findChild("contexts");

		xmlSequenceNode = xmlData->findChild("History");
		if (!xmlSequenceNode)
		{
			xmlSequenceNode = XmlHelpers::CreateXmlNode("History");
			xmlSequenceNode->setAttr("StartTime", 0);
			xmlSequenceNode->setAttr("EndTime", 0);
		}
		m_historyBackup = xmlSequenceNode->clone();

		const SControllerDef* controllerDef = mannequinSys.GetAnimationDatabaseManager().LoadControllerDef(xmlControllerDef->getAttr("filename"));
		if (!controllerDef)
		{
			CryLog("[CMannequinDialog::LoadPreviewFile] Invalid controllerDef file %s", xmlControllerDef->getAttr("filename"));
			return false;
		}

		const uint32 numContexts = xmlContexts ? xmlContexts->getChildCount() : 0;
		const uint32 numScopes = controllerDef->m_scopeIDs.GetNum();

		std::vector<SScopeContextData> newContextData;
		newContextData.reserve(numContexts);

		for (uint32 i = 0; i < numContexts; i++)
		{
			SScopeContextData contextDef;
			XmlNodeRef xmlContext = xmlContexts->getChild(i);
			contextDef.name = xmlContext->getAttr("name");
			contextDef.startActive = false;
			xmlContext->getAttr("enabled", contextDef.startActive);
			for (uint32 j = 0; j < eMEM_Max; j++)
			{
				contextDef.viewData[j].enabled = contextDef.startActive;
			}
			const char* databaseFilename = xmlContext->getAttr("database");
			const bool hasDatabase = (databaseFilename && (*databaseFilename != '\0'));
			if (hasDatabase)
			{
				contextDef.database = const_cast<IAnimationDatabase*>(mannequinSys.GetAnimationDatabaseManager().Load(databaseFilename));
			}
			else
			{
				contextDef.database = NULL;
			}
			contextDef.dataID = i;
			const char* contextData = xmlContext->getAttr("context");
			if (!contextData || !contextData[0])
			{
				contextDef.contextID = CONTEXT_DATA_NONE;
			}
			else
			{
				contextDef.contextID = controllerDef->m_scopeContexts.Find(contextData);
				if (contextDef.contextID == -1)
				{
					CryLog("[CMannequinDialog::LoadPreviewFile] Invalid preview file %s, couldn't find context scope %s in controllerDef %s", filename, xmlContext->getAttr("context"), xmlControllerDef->getAttr("filename"));
					return false;
				}
			}
			contextDef.changeCount = 0;
			const char* tagList = xmlContext->getAttr("tags");
			controllerDef->m_tags.TagListToFlags(tagList, contextDef.tags);
			contextDef.fragTags = xmlContext->getAttr("fragtags");
			const char* modelFName = xmlContext->getAttr("model");

			const char* controllerDefFilename = xmlContext->getAttr("controllerDef");
			if (controllerDefFilename && controllerDefFilename[0])
			{
				contextDef.pControllerDef = mannequinSys.GetAnimationDatabaseManager().LoadControllerDef(controllerDefFilename);
				if (!contextDef.pControllerDef)
				{
					CryLog("[CMannequinDialog::LoadPreviewFile] Invalid controllerDef file %s", controllerDefFilename);
					return false;
				}
			}
			const char* slaveDatabaseFilename = xmlContext->getAttr("slaveDatabase");
			if (slaveDatabaseFilename && slaveDatabaseFilename[0])
			{
				contextDef.pSlaveDatabase = mannequinSys.GetAnimationDatabaseManager().Load(slaveDatabaseFilename);
				if (!contextDef.pSlaveDatabase)
				{
					CryLog("[CMannequinDialog::LoadPreviewFile] Invalid slave database file %s", slaveDatabaseFilename);
					return false;
				}
			}

			if (hasDatabase && !contextDef.database)
			{
				string strBuffer;
				strBuffer.Format("Missing database %s create?", databaseFilename);

				if (CQuestionDialog::SQuestion(tr("Create new ADB?"), QString::fromUtf8(strBuffer.c_str()), QDialogButtonBox::Ok | QDialogButtonBox::Cancel) == QDialogButtonBox::Ok)
				{
					contextDef.database = mannequinSys.GetAnimationDatabaseManager().Create(databaseFilename, controllerDef->m_filename.c_str());
				}
				else
				{
					return false;
				}
			}

			if (i == 0)
			{
				m_wndFragmentEditorPage.ModelViewport()->LoadObject(modelFName);
				m_wndTransitionEditorPage.ModelViewport()->LoadObject(modelFName);
				m_wndPreviewerPage.ModelViewport()->LoadObject(modelFName);

				if (m_wndFragmentEditorPage.ModelViewport()->GetCharacterBase() == NULL)
				{
					string strBuffer;
					strBuffer.Format("[CMannequinDialog::LoadPreviewFile] Invalid file name %s, couldn't find character instance", modelFName);

					CQuestionDialog::SWarning(tr("Missing file"), QString::fromUtf8(strBuffer.c_str()));
					return false;
				}

				contextDef.SetCharacter(eMEM_FragmentEditor, m_wndFragmentEditorPage.ModelViewport()->GetCharacterBase());
				contextDef.SetCharacter(eMEM_TransitionEditor, m_wndTransitionEditorPage.ModelViewport()->GetCharacterBase());
				contextDef.SetCharacter(eMEM_Previewer, m_wndPreviewerPage.ModelViewport()->GetCharacterBase());

				contextDef.startLocation.SetIdentity();
			}
			else if (modelFName && modelFName[0])
			{
				const char* ext = PathUtil::GetExt(modelFName);
				const bool isCharInst = ((stricmp(ext, "chr") == 0) || (stricmp(ext, "cdf") == 0) || (stricmp(ext, "cga") == 0));

				if (isCharInst)
				{
					if (!contextDef.CreateCharInstance(modelFName))
					{
						string strBuffer;
						strBuffer.Format("[CMannequinDialog::LoadPreviewFile] Invalid file name %s, couldn't find character instance", modelFName);

						CQuestionDialog::SWarning(tr("Missing file"), QString::fromUtf8(strBuffer.c_str()));

						continue;
					}
				}
				else
				{
					if (!contextDef.CreateStatObj(modelFName))
					{
						string strBuffer;
						strBuffer.Format("[CMannequinDialog::LoadPreviewFile] Invalid file name %s, couldn't find stat obj", modelFName);

						CQuestionDialog::SWarning(tr("Missing file"), QString::fromUtf8(strBuffer.c_str()));

						continue;
					}
				}

				const char* attachment = xmlContext->getAttr("attachment");
				contextDef.attachment = attachment;

				const char* attachmentContext = xmlContext->getAttr("attachmentContext");
				contextDef.attachmentContext = attachmentContext;

				const char* attachmentHelper = xmlContext->getAttr("attachmentHelper");
				contextDef.attachmentHelper = attachmentHelper;

				contextDef.startLocation.SetIdentity();
				xmlContext->getAttr("startPosition", contextDef.startLocation.t);
				if (xmlContext->getAttr("startRotation", contextDef.startRotationEuler))
				{
					Ang3 radRotation(DEG2RAD(contextDef.startRotationEuler.x), DEG2RAD(contextDef.startRotationEuler.y), DEG2RAD(contextDef.startRotationEuler.z));
					contextDef.startLocation.q.SetRotationXYZ(radRotation);
				}
			}

			if (contextDef.database)
			{
				Validate(contextDef);
			}

			newContextData.push_back(contextDef);
		}

		m_contexts.backGroundObjects = NULL;
		m_contexts.backgroundProps.clear();
		XmlNodeRef xmlBackgroundNode = xmlData->findChild("Background");
		if (xmlBackgroundNode)
		{
			XmlNodeRef xmlBackgroundObjects = xmlBackgroundNode->findChild("Objects");
			if (xmlBackgroundObjects)
			{
				m_contexts.backGroundObjects = xmlBackgroundObjects->clone();
			}
			xmlBackgroundNode->getAttr("Pos", m_contexts.backgroundRootTran.t);
			xmlBackgroundNode->getAttr("Rotate", m_contexts.backgroundRootTran.q);

			XmlNodeRef xmlBackgroundProps = xmlBackgroundNode->findChild("Props");
			if (xmlBackgroundProps)
			{
				const uint32 numProps = xmlBackgroundProps->getChildCount();
				for (uint32 i = 0; i < numProps; i++)
				{
					XmlNodeRef xmlProp = xmlBackgroundProps->getChild(i);

					SMannequinContexts::SProp prop;
					prop.name = xmlProp->getAttr("Name");
					prop.entity = xmlProp->getAttr("Entity");

					m_contexts.backgroundProps.push_back(prop);
				}
			}
		}

		ClearContextViewData();

		m_contexts.previewFilename = filename;
		m_contexts.m_controllerDef = controllerDef;
		m_contexts.m_contextData = newContextData;
		m_contexts.m_scopeData.resize(numScopes);
		for (uint32 i = 0; i < numScopes; i++)
		{
			SScopeData& scopeDef = m_contexts.m_scopeData[i];

			scopeDef.name = controllerDef->m_scopeIDs.GetTagName(i);
			scopeDef.scopeID = i;
			scopeDef.contextID = controllerDef->m_scopeDef[i].context;
			scopeDef.layer = controllerDef->m_scopeDef[i].layer;
			scopeDef.numLayers = controllerDef->m_scopeDef[i].numLayers;
			scopeDef.mannContexts = &m_contexts;

			for (uint32 j = 0; j < eMEM_Max; j++)
			{
				scopeDef.fragTrack[j] = NULL;
				scopeDef.animNode[j] = NULL;
				scopeDef.context[j] = NULL;
			}
		}

		if (m_wndFragmentEditorPage.KeyProperties())
		{
			m_wndFragmentEditorPage.KeyProperties()->CreateAllVars();
		}

		if (m_wndTransitionEditorPage.KeyProperties())
		{
			m_wndTransitionEditorPage.KeyProperties()->CreateAllVars();
		}

		if (m_wndPreviewerPage.KeyProperties())
		{
			m_wndPreviewerPage.KeyProperties()->CreateAllVars();
		}

		return true;
	}

	return false;
}

void CMannequinDialog::ResavePreviewFile()
{
	SavePreviewFile(m_contexts.previewFilename);
}

bool CMannequinDialog::SavePreviewFile(const char* filename)
{
	const SControllerDef* pControllerDef = m_contexts.m_controllerDef;
	if (pControllerDef == NULL)
	{
		return false;
	}

	XmlNodeRef historyNode = m_historyBackup->clone();

	XmlNodeRef contextsNode = XmlHelpers::CreateXmlNode("contexts");
	const size_t numContexts = m_contexts.m_contextData.size();
	for (uint32 i = 0; i < numContexts; i++)
	{
		XmlNodeRef contextDefNode = XmlHelpers::CreateXmlNode("contextData");
		SScopeContextData& contextDef = m_contexts.m_contextData[i];

		contextDefNode->setAttr("name", contextDef.name);
		if (contextDef.startActive)
		{
			contextDefNode->setAttr("enabled", contextDef.startActive);
		}
		if (contextDef.database != NULL)
		{
			contextDefNode->setAttr("database", contextDef.database->GetFilename());
		}
		if (contextDef.pControllerDef != NULL)
		{
			contextDefNode->setAttr("controllerDef", contextDef.pControllerDef->m_filename.c_str());
		}
		if (contextDef.pSlaveDatabase != NULL)
		{
			contextDefNode->setAttr("slaveDatabase", contextDef.pSlaveDatabase->GetFilename());
		}

		const char* contextDataName = (contextDef.contextID == CONTEXT_DATA_NONE) ? "" : pControllerDef->m_scopeContexts.GetTagName(contextDef.contextID);
		contextDefNode->setAttr("context", contextDataName);

		CryStackStringT<char, 512> sTags;
		pControllerDef->m_tags.FlagsToTagList(contextDef.tags, sTags);
		if (!sTags.empty())
		{
			contextDefNode->setAttr("tags", sTags.c_str());
		}
		if (contextDef.fragTags.size() > 0)
		{
			contextDefNode->setAttr("fragtags", contextDef.fragTags);
		}

		if (i == 0)
		{
			assert(contextDef.viewData[0].charInst != NULL);
			if (contextDef.viewData[0].charInst != NULL)
				contextDefNode->setAttr("model", contextDef.viewData[0].charInst->GetFilePath());
		}
		else
		{
			if (contextDef.viewData[0].charInst)
			{
				contextDefNode->setAttr("model", contextDef.viewData[0].charInst->GetFilePath());
			}
			else if (contextDef.viewData[0].pStatObj)
			{
				contextDefNode->setAttr("model", contextDef.viewData[0].pStatObj->GetFilePath());
			}

			if (contextDef.attachment.size() > 0)
			{
				contextDefNode->setAttr("attachment", contextDef.attachment);
			}
			if (contextDef.attachmentContext.size() > 0)
			{
				contextDefNode->setAttr("attachmentContext", contextDef.attachmentContext);
			}
			if (contextDef.attachmentHelper.size() > 0)
			{
				contextDefNode->setAttr("attachmentHelper", contextDef.attachmentHelper);
			}

			if (!contextDef.startLocation.t.IsZero())
			{
				contextDefNode->setAttr("startPosition", contextDef.startLocation.t);
			}
			if (!contextDef.startRotationEuler.IsEquivalent(Ang3(ZERO)))
			{
				contextDefNode->setAttr("startRotation", contextDef.startRotationEuler);
			}
		}

		contextsNode->addChild(contextDefNode);
	}

	XmlNodeRef xmlBackground = NULL;
	if (m_contexts.backGroundObjects)
	{
		xmlBackground = contextsNode->createNode("background");
		xmlBackground->setAttr("Pos", m_contexts.backgroundRootTran.t);
		xmlBackground->setAttr("Rotate", m_contexts.backgroundRootTran.q);
		XmlNodeRef bkObjects = m_contexts.backGroundObjects->clone();
		xmlBackground->addChild(bkObjects);

		uint32 numProps = m_contexts.backgroundProps.size();
		if (numProps > 0)
		{
			XmlNodeRef xmlProps = XmlHelpers::CreateXmlNode("Props");
			xmlBackground->addChild(xmlProps);
			for (uint32 i = 0; i < numProps; i++)
			{
				SMannequinContexts::SProp& prop = m_contexts.backgroundProps[i];

				XmlNodeRef xmlProp = XmlHelpers::CreateXmlNode("Prop");
				xmlProp->setAttr("Name", prop.name);
				xmlProp->setAttr("Entity", prop.entity);
				xmlProps->addChild(xmlProp);
			}
		}
	}

	XmlNodeRef controllerDefNode = XmlHelpers::CreateXmlNode("controllerDef");
	controllerDefNode->setAttr("filename", pControllerDef->m_filename.c_str());

	// add all the children we've built above then save out the new/updated preview xml file
	XmlNodeRef previewNode = XmlHelpers::CreateXmlNode("MannequinPreview");
	previewNode->addChild(controllerDefNode);
	previewNode->addChild(contextsNode);
	previewNode->addChild(historyNode);
	if (xmlBackground)
	{
		previewNode->addChild(xmlBackground);
	}

	const bool saveSuccess = XmlHelpers::SaveXmlNode(previewNode, filename);
	return saveSuccess;
}

void CMannequinDialog::ClearContextData(const EMannequinEditorMode editorMode, const int scopeContextID)
{
	m_contexts.viewData[editorMode].m_pActionController->ClearScopeContext(scopeContextID);

	const uint32 numScopes = m_contexts.m_scopeData.size();
	SScopeContextData* pCurData = NULL;
	for (uint32 s = 0; s < numScopes; s++)
	{
		SScopeData& scopeData = m_contexts.m_scopeData[s];
		if (scopeData.contextID == scopeContextID)
		{
			pCurData = scopeData.context[editorMode];
			scopeData.context[editorMode] = NULL;
		}
	}

	if (pCurData)
	{
		assert(pCurData->viewData[editorMode].enabled);

		pCurData->viewData[editorMode].enabled = false;

		if (pCurData->attachment.length() > 0)
		{
			uint32 parentContextDataID = 0;

			uint32 parentContextID = 0;
			if (pCurData->attachmentContext.length() > 0)
			{
				parentContextID = m_contexts.m_controllerDef->m_scopeContexts.Find(pCurData->attachmentContext.c_str());

				const uint32 numScopes = m_contexts.m_scopeData.size();
				for (uint32 s = 0; s < numScopes; s++)
				{
					const SScopeData& scopeData = m_contexts.m_scopeData[s];
					if ((scopeData.contextID == parentContextID) && scopeData.context[editorMode])
					{
						parentContextDataID = scopeData.context[editorMode]->dataID;
						break;
					}
				}
			}

			ICharacterInstance* masterChar = m_contexts.m_contextData[parentContextDataID].viewData[editorMode].charInst;
			if (masterChar)
			{
				IAttachmentManager* attachmentManager = masterChar->GetIAttachmentManager();
				IAttachment* attachPt = attachmentManager->GetInterfaceByName(pCurData->attachment.c_str());

				if (attachPt)
				{
					attachPt->ClearBinding();

					attachPt->SetAttRelativeDefault(pCurData->viewData[editorMode].oldAttachmentLoc);
				}
			}
		}
		else
		{
			pCurData->viewData[editorMode].entity->Hide(true);
		}
	}
}

bool CMannequinDialog::EnableContextData(const EMannequinEditorMode editorMode, const int scopeContextDataID)
{
	const uint32 numContexts = m_contexts.m_contextData.size();

	for (uint32 i = 0; i < numContexts; i++)
	{
		SScopeContextData& contextData = m_contexts.m_contextData[i];
		if (contextData.dataID == scopeContextDataID)
		{
			if (!contextData.viewData[editorMode].enabled)
			{
				if (contextData.contextID != CONTEXT_DATA_NONE)
				{
					ClearContextData(editorMode, contextData.contextID);
				}

				if (contextData.attachment.length() > 0)
				{
					uint32 parentContextDataID = 0;
					if (contextData.attachmentContext.length() > 0)
					{
						const uint32 parentContextID = m_contexts.m_controllerDef->m_scopeContexts.Find(contextData.attachmentContext.c_str());

						const uint32 numScopes = m_contexts.m_scopeData.size();
						for (uint32 s = 0; s < numScopes; s++)
						{
							const SScopeData& scopeData = m_contexts.m_scopeData[s];
							if (scopeData.contextID == parentContextID)
							{
								if (scopeData.context[editorMode] != NULL)
								{
									parentContextDataID = scopeData.context[editorMode]->dataID;
									break;
								}
								else
								{
									// Failed to find a parent context, commonly weapons scopes/attachments need a weapon selecting first.
									return false;
								}
							}
						}
					}

					ICharacterInstance* masterChar = m_contexts.m_contextData[parentContextDataID].viewData[editorMode].charInst;
					if (masterChar)
					{
						IAttachmentManager* attachmentManager = masterChar->GetIAttachmentManager();
						IAttachment* attachPt = attachmentManager->GetInterfaceByName(contextData.attachment.c_str());

						if (attachPt)
						{
							contextData.viewData[editorMode].oldAttachmentLoc = attachPt->GetAttRelativeDefault();

							if (contextData.viewData[editorMode].charInst)
							{
								CSKELAttachment* chrAttachment = new CSKELAttachment();
								chrAttachment->m_pCharInstance = contextData.viewData[editorMode].charInst;

								attachPt->AddBinding(chrAttachment);
							}
							else
							{
								CCGFAttachment* cfgAttachment = new CCGFAttachment();
								cfgAttachment->pObj = contextData.viewData[editorMode].pStatObj;
								attachPt->AddBinding(cfgAttachment);

								if (contextData.attachmentHelper.length() > 0)
								{
									Matrix34 helperMat = contextData.viewData[editorMode].pStatObj->GetHelperTM(contextData.attachmentHelper.c_str());
									helperMat.InvertFast();

									QuatT requiredRelativeLocation = contextData.viewData[editorMode].oldAttachmentLoc * QuatT(helperMat.GetTranslation(), Quat(helperMat).GetNormalized());
									requiredRelativeLocation.q.Normalize();

									attachPt->SetAttRelativeDefault(requiredRelativeLocation);
								}
							}
						}
					}
				}
				else
				{
					contextData.viewData[editorMode].entity->Hide(false);
				}

				if (contextData.viewData[editorMode].m_pActionController)
				{
					m_contexts.viewData[editorMode].m_pActionController->SetSlaveController(*contextData.viewData[editorMode].m_pActionController, contextData.contextID, true, NULL);
				}
				else if (contextData.database)
				{
					m_contexts.viewData[editorMode].m_pActionController->SetScopeContext(contextData.contextID, *contextData.viewData[editorMode].entity, contextData.viewData[editorMode].charInst, contextData.database);
				}

				const uint32 numScopes = m_contexts.m_scopeData.size();
				for (uint32 s = 0; s < numScopes; s++)
				{
					SScopeData& scopeData = m_contexts.m_scopeData[s];
					if (scopeData.contextID == contextData.contextID)
					{
						scopeData.context[editorMode] = &contextData;
					}
				}
				contextData.viewData[editorMode].enabled = true;
			}
		}
	}

	return true;
}

bool CMannequinDialog::InitialiseToPreviewFile(const char* previewFile)
{
	XmlNodeRef sequenceNode;
	const bool loadedSetup = LoadPreviewFile(previewFile, sequenceNode);

	EnableContextEditor(loadedSetup);

	if (loadedSetup)
	{
		IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();

		const char* PAGE_POSTFIX[eMEM_Max] = { "", "_Prv", "_Trn" };

		for (uint32 em = 0; em < eMEM_Max; em++)
		{
			if (!m_contexts.m_contextData.empty())
			{
				ICharacterInstance* pIChar = m_contexts.m_contextData[0].viewData[em].charInst;
				if (pIChar)
				{
					pIChar->GetISkeletonAnim()->SetAnimationDrivenMotion(true);

					ISkeletonPose& skelPose = *pIChar->GetISkeletonPose();
					IAnimationPoseBlenderDir* pPoseBlenderAim = skelPose.GetIPoseBlenderAim();
					if (pPoseBlenderAim)
					{
						pPoseBlenderAim->SetState(false);
						pPoseBlenderAim->SetLayer(3);
						pPoseBlenderAim->SetTarget(Vec3(0.0f, 0.0f, 0.0f));
						pPoseBlenderAim->SetFadeoutAngle(DEG2RAD(180.0f));
					}

					IAnimationPoseBlenderDir* pPoseBlenderLook = skelPose.GetIPoseBlenderLook();
					if (pPoseBlenderLook)
					{
						pPoseBlenderLook->SetState(false);
					}
				}
			}

			IEntity* pMannEntity = NULL;
			IEntityClass* pEntityClass = gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
			assert(pEntityClass);
			for (uint32 i = 0; i < m_contexts.m_contextData.size(); i++)
			{
				SScopeContextData& context = m_contexts.m_contextData[i];

				SEntitySpawnParams params;
				params.pClass = pEntityClass;
				string name = context.name + PAGE_POSTFIX[em];
				params.sName = name;
				params.vPosition.Set(0.0f, 0.0f, 0.0f);
				params.qRotation.SetIdentity();
				params.nFlags |= ENTITY_FLAG_CLIENT_ONLY;

				context.viewData[em].entity = gEnv->pEntitySystem->SpawnEntity(params, true);
				assert(context.viewData[em].entity);
				if (context.viewData[em].charInst)
				{
					context.viewData[em].entity->SetCharacter(context.viewData[em].charInst, 0);
				}
				else
				{
					context.viewData[em].entity->SetStatObj(context.viewData[em].pStatObj, 0, false);
				}

				if (context.pControllerDef)
				{
					context.viewData[em].m_pAnimContext = new SEditorAnimationContext(this, *context.pControllerDef);
					context.viewData[em].m_pActionController = mannequinSys.CreateActionController(context.viewData[em].entity, *context.viewData[em].m_pAnimContext);
					context.viewData[em].m_pActionController->SetScopeContext(0, *context.viewData[em].entity, context.viewData[em].charInst, context.pSlaveDatabase ? context.pSlaveDatabase : context.database);
				}

				if (!pMannEntity)
				{
					pMannEntity = context.viewData[em].entity;
				}
				else
				{
					context.viewData[em].entity->Hide(true);
				}
			}
			m_contexts.viewData[em].m_pEntity = pMannEntity;

			m_contexts.viewData[em].m_pAnimContext = new SEditorAnimationContext(this, *m_contexts.m_controllerDef);
			m_contexts.viewData[em].m_pActionController = mannequinSys.CreateActionController(pMannEntity, *m_contexts.viewData[em].m_pAnimContext);

			m_contexts.potentiallyActiveScopes = 0;
			const uint32 numContextData = m_contexts.m_contextData.size();
			uint32 installedContexts = 0;
			for (uint32 i = 0; i < numContextData; i++)
			{
				SScopeContextData& contextData = m_contexts.m_contextData[i];
				const uint32 contextFlag = (contextData.contextID == CONTEXT_DATA_NONE) ? 0 : (1 << contextData.contextID);
				const uint32 numScopes = m_contexts.m_scopeData.size();
				for (uint32 s = 0; s < numScopes; s++)
				{
					if (m_contexts.m_scopeData[s].contextID == contextData.contextID)
					{
						m_contexts.potentiallyActiveScopes |= BIT64(m_contexts.m_scopeData[s].scopeID);
					}
				}

				if (((installedContexts & contextFlag) == 0) && contextData.viewData[em].enabled)
				{
					contextData.viewData[em].enabled = false;
					EnableContextData((EMannequinEditorMode)em, i);
					installedContexts |= contextFlag;
				}
			}

			//--- Create background objects
			SMannequinContextViewData::TBackgroundObjects& backgroundObjects = m_contexts.viewData[em].backgroundObjects;
			backgroundObjects.clear();
			if (m_contexts.backGroundObjects)
			{
				QuatT inverseRoot = m_contexts.backgroundRootTran.GetInverted();
				GetIEditorImpl()->GetIUndoManager()->Suspend();
				CObjectArchive ar(GetIEditorImpl()->GetObjectManager(), m_contexts.backGroundObjects, true);
				ar.EnableProgressBar(false); // No progress bar is shown when loading objects.
				CRandomUniqueGuidProvider guidProvider;
				ar.SetGuidProvider(&guidProvider);
				ar.LoadObjects(m_contexts.backGroundObjects);
				ar.ResolveObjects();
				const int numObjects = ar.GetLoadedObjectsCount();
				for (int i = 0; i < numObjects; i++)
				{
					CBaseObject* pObj = ar.GetLoadedObject(i);
					if (pObj)
					{
						// TODO Jean: review
						// pObj->SetFlags(OBJFLAG_NOTINWORLD);

						if (!pObj->GetParent())
						{
							QuatT childTran(pObj->GetPos(), pObj->GetRotation());
							QuatT adjustedTran = inverseRoot * childTran;
							pObj->SetPos(adjustedTran.t);
							pObj->SetRotation(adjustedTran.q);
							backgroundObjects.push_back(pObj);

							//--- Store off the IDs for each prop
							if (dynamic_cast<const CEntityObject*>(pObj))
							{
								CEntityObject* pEntObject = (CEntityObject*)pObj;
								const uint32 numProps = m_contexts.backgroundProps.size();
								for (uint32 i = 0; i < numProps; i++)
								{
									if (pObj->GetName() == m_contexts.backgroundProps[i].entity.GetString())
									{
										m_contexts.backgroundProps[i].entityID[em] = pEntObject->GetIEntity()->GetId();
									}
								}
							}
						}
					}
				}
				GetIEditorImpl()->GetIUndoManager()->Resume();
			}
		}

		FragmentBrowser()->ClearSelectedItemData();
		PopulateTagList();

		m_wndFragmentEditorPage.InitialiseToPreviewFile(sequenceNode);
		m_wndTransitionEditorPage.InitialiseToPreviewFile(sequenceNode);
		m_wndPreviewerPage.InitialiseToPreviewFile();

		m_pFileChangeWriter->SetControllerDef(m_contexts.m_controllerDef);

		EnableMenuCommand(ID_MANNEQUIN_TOOLS_LISTUSEDANIMATIONSCURRENTPREVIEW, true);
		StopEditingFragment();
	}

	return loadedSetup;
}

void CMannequinDialog::LoadNewPreviewFile(const char* previewFile)
{
	m_bPreviewFileLoaded = false;
	EnableMenuCommand(ID_PREVIEWER_NEWSEQUENCE, false);
	EnableMenuCommand(ID_PREVIEWER_LOADSEQUENCE, false);
	EnableMenuCommand(ID_PREVIEWER_SAVESEQUENCE, false);

	if (previewFile == NULL)
		previewFile = m_contexts.previewFilename.c_str();

	if (GetIEditorImpl()->GetGameEngine()->IsInGameMode() || GetIEditorImpl()->GetGameEngine()->GetSimulationMode())
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Can't load preview file '%s' while game mode simulation is active!", previewFile);
		return;
	}

	if (InitialiseToPreviewFile(previewFile))
	{
		m_wndFragmentBrowser->SetScopeContext(-1);
		m_wndFragmentBrowser->SetContext(m_contexts);
		m_wndTransitionBrowser->SetContext(m_contexts);

		m_wndFragmentEditorPage.ModelViewport()->ClearCharacters();
		m_wndTransitionEditorPage.ModelViewport()->ClearCharacters();
		m_wndPreviewerPage.ModelViewport()->ClearCharacters();

		for (uint32 i = 0; i < m_contexts.m_contextData.size(); i++)
		{
			const SScopeContextData& contextData = m_contexts.m_contextData[i];
			if (contextData.attachment.length() == 0)
			{
				m_wndFragmentEditorPage.ModelViewport()->AddCharacter(contextData.viewData[eMEM_FragmentEditor].entity, contextData.startLocation);
				m_wndTransitionEditorPage.ModelViewport()->AddCharacter(contextData.viewData[eMEM_TransitionEditor].entity, contextData.startLocation);
				m_wndPreviewerPage.ModelViewport()->AddCharacter(contextData.viewData[eMEM_Previewer].entity, contextData.startLocation);
			}
		}

		m_wndFragmentEditorPage.ModelViewport()->OnLoadPreviewFile();
		m_wndTransitionEditorPage.ModelViewport()->OnLoadPreviewFile();
		m_wndPreviewerPage.ModelViewport()->OnLoadPreviewFile();

		m_wndFragmentEditorPage.TrackPanel()->SetFragment(FRAGMENT_ID_INVALID);

		m_bPreviewFileLoaded = true;
		EnableMenuCommand(ID_PREVIEWER_NEWSEQUENCE, true);
		EnableMenuCommand(ID_PREVIEWER_LOADSEQUENCE, true);
		EnableMenuCommand(ID_PREVIEWER_SAVESEQUENCE, true);
	}
}

QAction* CMannequinDialog::AddMenuAction(QMenu* pMenu, uint32 commandId, const char* text, void (CMannequinDialog::*callback)())
{
	QAction* pAction = pMenu->addAction(tr(text));
	connect(pAction, &QAction::triggered, this, [this, callback]() { (this->*callback)(); });
	m_menuActions[commandId] = pAction;
	return pAction;
}

void CMannequinDialog::BuildMenus(QVBoxLayout* pRootLayout)
{
	auto* pMenuBar = new QMenuBar(this);

	QMenu* pFileMenu = pMenuBar->addMenu(tr("File"));
	AddMenuAction(pFileMenu, ID_FILE_LOADPREVIEWSETUP, "Load Preview Setup...", &CMannequinDialog::OnMenuLoadPreviewFile);
	pFileMenu->addSeparator();
	AddMenuAction(pFileMenu, ID_FILE_CONTEXTEDITOR, "Preview Editor...", &CMannequinDialog::OnContexteditor);
	AddMenuAction(pFileMenu, ID_FILE_ANIMDBEDITOR, "Animation DB Editor...", &CMannequinDialog::OnAnimDBEditor);
	AddMenuAction(pFileMenu, ID_FILE_TAGDEFINITIONEDITOR, "Tag Definition Editor...", &CMannequinDialog::OnTagDefinitionEditor);
	pFileMenu->addSeparator();
	AddMenuAction(pFileMenu, ID_FILE_SAVEALLCHANGES, "Save Changes...", &CMannequinDialog::OnSave);
	AddMenuAction(pFileMenu, ID_FILE_REEXPORTALLFILES, "Re-export All...", &CMannequinDialog::OnReexportAll);

	QMenu* pPreviewMenu = pMenuBar->addMenu(tr("Previewer"));
	AddMenuAction(pPreviewMenu, ID_PREVIEWER_NEWSEQUENCE, "New Sequence", &CMannequinDialog::OnNewSequence);
	AddMenuAction(pPreviewMenu, ID_PREVIEWER_LOADSEQUENCE, "Load Sequence...", &CMannequinDialog::OnLoadSequence);
	AddMenuAction(pPreviewMenu, ID_PREVIEWER_SAVESEQUENCE, "Save Sequence...", &CMannequinDialog::OnSaveSequence);

	QMenu* pToolsMenu = pMenuBar->addMenu(tr("Tools"));
	AddMenuAction(pToolsMenu, ID_MANNEQUIN_TOOLS_LISTUSEDANIMATIONS, "List Used Animations...", &CMannequinDialog::OnToolsListUsedAnimations);
	AddMenuAction(pToolsMenu, ID_MANNEQUIN_TOOLS_LISTUSEDANIMATIONSCURRENTPREVIEW, "List Used Animations (Current Preview)...", &CMannequinDialog::OnToolsListUsedAnimationsForCurrentPreview);

	pRootLayout->addWidget(pMenuBar);
}

void CMannequinDialog::BuildInterface()
{

	m_bPreviewFileLoaded = false;
	m_bRefreshingTagCtrl = false;

	auto* pRootLayout = new QVBoxLayout;
	pRootLayout->setContentsMargins(0, 0, 0, 0);
	pRootLayout->setSpacing(0);
	BuildMenus(pRootLayout);

	m_pMainSplitter = new QSplitter(Qt::Horizontal, this);
	m_pMainSplitter->setChildrenCollapsible(false);
	m_pMainSplitter->setHandleWidth(4);
	m_pBrowserTabs = new QTabWidget;
	m_pEditorTabs = new QTabWidget;

	m_wndFragmentEditorPage.Initialize();
	m_wndTransitionEditorPage.Initialize();
	m_wndPreviewerPage.Initialize();

	m_pFragmentSplitter = new QSplitter(Qt::Vertical, m_pBrowserTabs);
	m_wndFragmentBrowser = new CFragmentBrowser(*m_wndFragmentEditorPage.TrackPanel(), m_pFragmentSplitter);
	m_pFragmentSplitter->addWidget(m_wndFragmentBrowser);

	m_wndTagsPanel = new CPropertiesPanel(m_pFragmentSplitter);
	m_wndTagsPanel->SetTitle("No Fragment Selected");
	m_wndTagsPanel->GetPropertyCtrl()->setHeaderHidden(true);
	m_wndTagsPanel->GetPropertyCtrl()->setStyleSheet(QStringLiteral(
		"QTreeView { background-color: rgb(248, 248, 248); color: rgb(35, 35, 35); }"));
	const auto titleLabels = m_wndTagsPanel->findChildren<QLabel*>(QString(), Qt::FindDirectChildrenOnly);
	if (!titleLabels.isEmpty())
	{
		QLabel* pTitle = titleLabels.front();
		pTitle->setText(tr("No Fragment Selected"));
		pTitle->setAlignment(Qt::AlignCenter);
		pTitle->setFixedHeight(22);
		pTitle->setStyleSheet(QStringLiteral(
			"background-color: rgb(0, 112, 145); color: white; font-weight: bold;"
			"border: 1px solid rgb(24, 24, 24);"));
	}
	m_wndTagsPanel->setEnabled(false);
	m_pFragmentSplitter->addWidget(m_wndTagsPanel);
	m_pFragmentSplitter->setChildrenCollapsible(false);
	m_pFragmentSplitter->setHandleWidth(4);
	m_pFragmentSplitter->setSizes({ 410, 260 });
	m_pBrowserTabs->addTab(m_pFragmentSplitter, tr("Fragments"));

	m_wndSequenceBrowser = new CSequenceBrowser(m_wndPreviewerPage, m_pBrowserTabs);
	m_pBrowserTabs->addTab(m_wndSequenceBrowser, tr("Sequences"));

	m_wndTransitionBrowser = new CTransitionBrowser(m_wndTransitionEditorPage, m_pBrowserTabs);
	m_pBrowserTabs->addTab(m_wndTransitionBrowser, tr("Transitions"));

	m_fragmentEditorTab = m_pEditorTabs->addTab(&m_wndFragmentEditorPage, tr("Fragment Editor"));
	m_transitionEditorTab = m_pEditorTabs->addTab(&m_wndTransitionEditorPage, tr("Transition Editor"));
	m_previewerTab = m_pEditorTabs->addTab(&m_wndPreviewerPage, tr("Previewer"));
	m_errorReportTab = m_pEditorTabs->addTab(m_wndErrorReport, tr("Mannequin Error Report"));

	m_pMainSplitter->addWidget(CreateTabbedPane(m_pBrowserTabs));
	m_pMainSplitter->addWidget(CreateTabbedPane(m_pEditorTabs));
	m_pMainSplitter->setSizes({ 415, 775 });
	pRootLayout->addWidget(m_pMainSplitter, 1);
	SetContent(pRootLayout);

	EnableMenuCommand(ID_MANNEQUIN_TOOLS_LISTUSEDANIMATIONSCURRENTPREVIEW, false);
	EnableMenuCommand(ID_PREVIEWER_NEWSEQUENCE, false);
	EnableMenuCommand(ID_PREVIEWER_LOADSEQUENCE, false);
	EnableMenuCommand(ID_PREVIEWER_SAVESEQUENCE, false);

	m_wndFragmentBrowser->SetOnScopeContextChangedCallback(functor(*this, &CMannequinDialog::OnFragmentBrowserScopeContextChanged));
	UpdateAnimationDBEditorMenuItemEnabledState();

	LoadLayoutFromXML();
	LoadPanels();
	LoadCheckboxes();

	{
		const ICVar* const pCVarOverridePreviewFile = gEnv->pConsole->GetCVar("mn_override_preview_file");
		const char* szDefaultPreviewFile = NULL;
		if (pCVarOverridePreviewFile && pCVarOverridePreviewFile->GetString() && pCVarOverridePreviewFile->GetString()[0])
		{
			szDefaultPreviewFile = pCVarOverridePreviewFile->GetString();
		}
		else
		{
			szDefaultPreviewFile = gMannequinPreferences.defaultPreviewFile;
		}

		LoadNewPreviewFile(PathUtil::GamePathToCryPakPath(szDefaultPreviewFile));

		RefreshAndActivateErrorReport();
		if (!m_wndErrorReport->HasErrors())
		{
			ShowFragmentEditor();
		}
	}
}

void CMannequinDialog::LoadLayoutFromXML()
{
	string xmlLocation = gEnv->pCryPak->GetAlias("%USER%");
	xmlLocation.append("\\Sandbox\\Mannequin\\Layout.xml");

	m_LayoutFromXML = GetISystem()->LoadXmlFromFile(xmlLocation);
}

void CMannequinDialog::SaveLayoutToXML()
{
	XmlNodeRef xmlLayout = GetISystem()->CreateXmlNode("MannequinLayout");
	xmlLayout->setAttr("QtLayoutVersion", kMannequinQtLayoutVersion);

	// Panels
	m_wndFragmentEditorPage.SaveLayout(xmlLayout);
	m_wndTransitionEditorPage.SaveLayout(xmlLayout);
	m_wndPreviewerPage.SaveLayout(xmlLayout);
	const QList<int> mainSizes = m_pMainSplitter->sizes();
	const QList<int> fragmentSizes = m_pFragmentSplitter->sizes();
	xmlLayout->setAttr("MainLeft", mainSizes.value(0));
	xmlLayout->setAttr("MainRight", mainSizes.value(1));
	xmlLayout->setAttr("FragmentBrowser", fragmentSizes.value(0));
	xmlLayout->setAttr("FragmentPaneTags", fragmentSizes.value(1));

	// Checkboxes
	m_wndFragmentBrowser->SaveLayout(xmlLayout);

	string xmlLocation = gEnv->pCryPak->GetAlias("%USER%");
	xmlLocation.append("\\Sandbox\\Mannequin\\Layout.xml");
	xmlLayout->saveToFile(xmlLocation);
}

void CMannequinDialog::LoadPanels()
{
	if (!m_LayoutFromXML)
	{
		return;
	}
	int layoutVersion = 0;
	m_LayoutFromXML->getAttr("QtLayoutVersion", layoutVersion);
	if (layoutVersion != kMannequinQtLayoutVersion)
		return;

	m_wndFragmentEditorPage.LoadLayout(m_LayoutFromXML);
	m_wndTransitionEditorPage.LoadLayout(m_LayoutFromXML);
	m_wndPreviewerPage.LoadLayout(m_LayoutFromXML);

	int mainLeft = 415;
	int mainRight = 775;
	int fragmentBrowser = 410;
	int fragmentTags = 260;
	m_LayoutFromXML->getAttr("MainLeft", mainLeft);
	m_LayoutFromXML->getAttr("MainRight", mainRight);
	m_LayoutFromXML->getAttr("FragmentBrowser", fragmentBrowser);
	m_LayoutFromXML->getAttr("FragmentPaneTags", fragmentTags);
	m_pMainSplitter->setSizes({ mainLeft, mainRight });
	m_pFragmentSplitter->setSizes({ fragmentBrowser, fragmentTags });
}

void CMannequinDialog::LoadCheckboxes()
{
	if (!m_LayoutFromXML)
	{
		return;
	}

	m_wndFragmentBrowser->LoadLayout(m_LayoutFromXML);
}

void CMannequinDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	if (m_wndFragmentEditorPage.TrackPanel())
	{
		m_wndFragmentEditorPage.TrackPanel()->OnEditorNotifyEvent(event);
	}
	switch (event)
	{
	case eNotify_OnClearLevelContents:
		ClearContextEntities();
		ClearContextViewData();
		break;
	case eNotify_OnBeginSceneOpen:
	case eNotify_OnBeginNewScene:
	case eNotify_OnEndLoad:
		ReloadContextEntities();
		break;
	//case eNotify_OnBeginNewScene:
	//case eNotify_OnClearLevelContents:
	//	SetCurrentSequence(NULL);
	//	break;
	//case eNotify_OnBeginSceneOpen:
	//	m_bInLevelLoad = true;
	//	m_wndTrackProps.Reset();
	//	break;
	//case eNotify_OnEndSceneOpen:
	//	m_bInLevelLoad = false;
	//	ReloadSequences();
	//	break;
	//case eNotify_OnMissionChange:
	//	if (!m_bInLevelLoad)
	//		ReloadSequences();
	//	break;
	case eNotify_OnUpdateSequencerKeySelection:
		m_wndFragmentEditorPage.KeyProperties()->OnKeySelectionChange();
		m_wndPreviewerPage.KeyProperties()->OnKeySelectionChange();
		m_wndTransitionEditorPage.KeyProperties()->OnKeySelectionChange();
		m_wndFragmentEditorPage.CreateLocators();
		break;
	case eNotify_OnUpdateSequencer:
		m_wndTransitionEditorPage.OnUpdateTV();
		m_wndPreviewerPage.OnUpdateTV();
		if (m_wndFragmentEditorPage.TrackPanel())
		{
			m_wndFragmentEditorPage.Nodes()->SetSequence(m_wndFragmentEditorPage.TrackPanel()->GetSequence());
		}
		break;
	case eNotify_OnUpdateSequencerKeys:
		break;
	case eNotify_OnIdleUpdate:
		Update();
		break;
	}
}

void CMannequinDialog::OnRender()
{
	//if (m_sequenceAnalyser)
	//{
	//	bool isDraggingTime = m_wndKeys->IsDraggingTime();
	//	float dsTime = m_wndKeys->GetTime();

	//	const float XPOS = 200.0f, YPOS = 60.0f, FONT_SIZE = 2.0f, FONT_COLOUR[4] = {1,1,1,1};
	//	IRenderAuxText::Draw2dLabel(XPOS, YPOS, FONT_SIZE, FONT_COLOUR, false, "%s %f", isDraggingTime ? "Dragging Time" : "Not Dragging", dsTime);
	//}
}

void CMannequinDialog::Update()
{
	if (m_bPreviewFileLoaded)
	{
		m_wndFragmentBrowser->Update();
		m_wndFragmentEditorPage.Update();
		m_wndPreviewerPage.Update();
		m_wndTransitionEditorPage.Update();
	}
}

bool CMannequinDialog::CheckChangedData()
{
	return m_pFileChangeWriter->ShowFileManager() != eFMR_Cancel;
}

void CMannequinDialog::OnMoveLocator(EMannequinEditorMode editorMode, uint32 refID, const char* locatorName, const QuatT& transform)
{
	SFragmentHistoryContext* historyContext = NULL;
	if (editorMode == eMEM_Previewer)
	{
		historyContext = m_wndPreviewerPage.FragmentHistory();
	}
	else if (editorMode == eMEM_TransitionEditor)
	{
		historyContext = m_wndTransitionEditorPage.FragmentHistory();
	}
	else
	{
		historyContext = m_wndFragmentEditorPage.TrackPanel()->GetFragmentHistory();
	}

	if (refID < historyContext->m_history.m_items.size())
	{
		historyContext->m_history.m_items[refID].param.value = transform;

		const uint32 numTracks = historyContext->m_tracks.size();
		for (uint32 i = 0; i < numTracks; i++)
		{
			CSequencerTrack* animTrack = historyContext->m_tracks[i];
			if (animTrack->GetParameterType() == SEQUENCER_PARAM_PARAMS)
			{
				CParamKey paramKey;
				const int numKeys = animTrack->GetNumKeys();
				for (int k = 0; k < numKeys; k++)
				{
					animTrack->GetKey(k, &paramKey);

					if (paramKey.historyItem == refID)
					{
						paramKey.parameter.value = transform;
						animTrack->SetKey(k, &paramKey);
						break;
					}
				}
			}
		}
	}
	else
	{
		CSequencerUtils::SelectedKeys selectedKeys;
		CSequencerUtils::GetSelectedKeys(m_wndFragmentEditorPage.TrackPanel()->GetSequence(), selectedKeys);

		uint iIndex = refID - historyContext->m_history.m_items.size();

		assert(iIndex < selectedKeys.keys.size());

		CSequencerUtils::SelectedKey& selectedKey = selectedKeys.keys[iIndex];

		const ESequencerParamType paramType = selectedKey.pTrack->GetParameterType();
		assert(paramType == SEQUENCER_PARAM_PROCLAYER);

		CProcClipKey* key = (CProcClipKey*)selectedKey.pTrack->GetKey(selectedKey.nKey);

		assert(key != NULL);
		if (key->pParams)
		{
			key->pParams->OnEditorMovedTransformGizmo(transform);
			selectedKey.pTrack->OnChange();
		}
	}

	FragmentEditor()->KeyProperties()->ForceUpdate();
}

void CMannequinDialog::EditFragmentByKey(const CFragmentKey& key, int contextID)
{
	if (key.fragmentID != FRAGMENT_ID_INVALID)
	{
		EditFragment(key.fragmentID, key.tagStateFull, contextID);
	}
}

void CMannequinDialog::EditFragment(FragmentID fragID, const SFragTagState& tagState, int contextID)
{
	m_wndFragmentEditorPage.SetTagState(fragID, tagState);

	ActionScopes scopeMask = m_contexts.m_controllerDef->GetScopeMask(fragID, tagState);
	ActionScopes filteredScopeMask = scopeMask & m_contexts.viewData[eMEM_FragmentEditor].m_pActionController->GetActiveScopeMask();

	if (filteredScopeMask)
	{
		if (contextID >= 0)
		{
			const uint32 numScopes = m_contexts.m_scopeData.size();
			for (uint32 s = 0; s < numScopes; s++)
			{
				if (m_contexts.m_scopeData[s].contextID == contextID)
				{
					if (m_contexts.m_scopeData[s].context[eMEM_FragmentEditor])
					{
						m_wndFragmentBrowser->SetScopeContext(m_contexts.m_scopeData[s].context[eMEM_FragmentEditor]->dataID);
					}
					break;
				}
			}
		}
		m_wndFragmentBrowser->SelectFragment(fragID, tagState);
		m_contexts.viewData[eMEM_FragmentEditor].m_pAnimContext->state = tagState.globalTags;
		m_wndFragmentEditorPage.Nodes()->SetSequence(m_wndFragmentEditorPage.TrackPanel()->GetSequence());
	}
}

void CMannequinDialog::EditTransitionByKey(const struct CFragmentKey& key, int contextID)
{
	if (key.transition && (key.tranFragFrom != FRAGMENT_ID_INVALID) && (key.tranFragTo != FRAGMENT_ID_INVALID))
	{
		TTransitionID transition(key.tranFragFrom, key.tranFragTo, key.tranTagFrom, key.tranTagTo, key.tranBlendUid);
		m_wndTransitionBrowser->SelectAndOpenRecord(transition);
	}
}

void CMannequinDialog::OnSave()
{
	m_wndFragmentEditorPage.TrackPanel()->FlushChanges();

	if (m_pFileChangeWriter->ShowFileManager() == eFMR_NoChanges)
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_COMMENT, "There are no modified files");
	}
	else
	{
		// Force a reload of the key properties to clear out the per-property "modified" flag
		m_wndFragmentEditorPage.KeyProperties()->ForceUpdate();
	}

	m_wndFragmentEditorPage.TrackPanel()->SetCurrentFragment();
}

void CMannequinDialog::OnReexportAll()
{
	m_wndFragmentEditorPage.TrackPanel()->FlushChanges();

	LoadMannequinFolder();

	if (m_pFileChangeWriter->ShowFileManager(true) == eFMR_NoChanges)
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_COMMENT, "There are no modified files");
	}
	else
	{
		// Force a reload of the key properties to clear out the per-property "modified" flag
		m_wndFragmentEditorPage.KeyProperties()->ForceUpdate();
	}

	m_wndFragmentEditorPage.TrackPanel()->SetCurrentFragment();
}

void CMannequinDialog::Validate()
{
	const uint32 numContexts = m_contexts.m_contextData.size();
	m_wndErrorReport->Clear();
	for (uint32 i = 0; i < numContexts; i++)
	{
		SScopeContextData& contextDef = m_contexts.m_contextData[i];
		Validate(contextDef);
	}

	RefreshAndActivateErrorReport();
}

void CMannequinDialog::OnNewSequence()
{
	m_wndPreviewerPage.OnNewSequence();
	ShowPreviewer();
}

void CMannequinDialog::OnLoadSequence()
{
	HelperQtWindowSetInactiveRAII qt_window;

	m_wndPreviewerPage.OnLoadSequence();
	ShowPreviewer();
}

void CMannequinDialog::OnSaveSequence()
{
	m_wndPreviewerPage.OnSaveSequence();
}

void CMannequinDialog::OnViewFragmentEditor()
{
	ShowFragmentEditor();
}

void CMannequinDialog::OnViewPreviewer()
{
	ShowPreviewer();
}

void CMannequinDialog::OnViewTransitionEditor()
{
	ShowTransitionEditor();
}

void CMannequinDialog::OnViewErrorReport()
{
	ShowErrorReport();
}

void CMannequinDialog::ShowFragmentEditor()
{
	m_pEditorTabs->setCurrentIndex(m_fragmentEditorTab);
}

void CMannequinDialog::ShowTransitionEditor()
{
	m_pEditorTabs->setCurrentIndex(m_transitionEditorTab);
}

void CMannequinDialog::ShowPreviewer()
{
	m_pEditorTabs->setCurrentIndex(m_previewerTab);
}

void CMannequinDialog::ShowErrorReport()
{
	m_pEditorTabs->setCurrentIndex(m_errorReportTab);
}

void CMannequinDialog::ShowFragmentsPane()
{
	m_pBrowserTabs->setCurrentIndex(0);
}

void CMannequinDialog::ShowTransitionsPane()
{
	m_pBrowserTabs->setCurrentIndex(2);
}

bool CMannequinDialog::IsFragmentEditorActive() const
{
	return m_pEditorTabs->currentIndex() == m_fragmentEditorTab;
}

bool CMannequinDialog::IsTransitionEditorActive() const
{
	return m_pEditorTabs->currentIndex() == m_transitionEditorTab;
}

bool CMannequinDialog::IsPreviewerActive() const
{
	return m_pEditorTabs->currentIndex() == m_previewerTab;
}

struct SErrorContext
{
	CMannErrorReportDialog*  errorReport;
	const SScopeContextData* contextDef;
};

void OnErrorCallback(const SMannequinErrorReport& errorReport, CMannErrorRecord::ESeverity errorSeverity, void* _context)
{
	SErrorContext* errContext = (SErrorContext*) _context;

	CMannErrorRecord err;
	err.error = errorReport.error;
	err.type = errorReport.errorType;
	err.file = errContext->contextDef->database->GetFilename();
	err.severity = errorSeverity;
	err.flags = CMannErrorRecord::FLAG_NOFILE;
	err.fragmentID = errorReport.fragID;
	err.tagState = errorReport.tags;
	err.fragmentIDTo = errorReport.fragIDTo;
	err.tagStateTo = errorReport.tagsTo;
	err.fragOptionID = errorReport.fragOptionID;
	err.contextDef = errContext->contextDef;
	errContext->errorReport->AddError(err);
}

void ErrorCallback(const SMannequinErrorReport& errorReport, void* _context)
{
	OnErrorCallback(errorReport, CMannErrorRecord::ESEVERITY_ERROR, _context);
}

void WarningCallback(const SMannequinErrorReport& errorReport, void* _context)
{
	OnErrorCallback(errorReport, CMannErrorRecord::ESEVERITY_WARNING, _context);
}

void CMannequinDialog::Validate(const SScopeContextData& contextDef)
{
	SErrorContext errorContext;
	errorContext.contextDef = &contextDef;
	errorContext.errorReport = m_wndErrorReport;

	IAnimationDatabase* animDB = contextDef.database;

	if (animDB)
	{
		//--- TODO: Add in an option to perform the full warning level of the error checking
		animDB->Validate(contextDef.animSet, &ErrorCallback, NULL, &errorContext);
	}
}

bool CMannequinDialog::CanQuit(std::vector<string>& unsavedChanges)
{
	return CheckChangedData();
}

void CMannequinDialog::StopEditingFragment()
{
	m_pEditorTabs->setTabText(m_fragmentEditorTab, tr("Fragment Editor"));
	m_wndTagsPanel->SetTitle("No Fragment Selected");
	m_wndTagsPanel->setEnabled(false);
	m_wndFragmentEditorPage.Reset();
}

void CMannequinDialog::FindFragmentReferences(const string& fragmentName)
{
	ShowTransitionsPane();
	m_wndTransitionBrowser->FindFragmentReferences(fragmentName.c_str());

	if (m_pEditorTabs->currentIndex() != m_transitionEditorTab)
	{
		m_wndTransitionEditorPage.ClearSequence();
	}
}

void CMannequinDialog::FindTagReferences(const string& tagName)
{
	string filteredName = tagName;
	filteredName.Replace('+', ' ');

	ShowTransitionsPane();
	m_wndTransitionBrowser->FindTagReferences(filteredName.c_str());

	if (m_pEditorTabs->currentIndex() != m_transitionEditorTab)
	{
		m_wndTransitionEditorPage.ClearSequence();
	}
}

void CMannequinDialog::FindClipReferences(const CClipKey& key)
{
	string icafName = key.GetFileName();
	int startIndex = icafName.ReverseFind('/') + 1;
	icafName.Delete(0, startIndex);

	ShowTransitionsPane();
	m_wndTransitionBrowser->FindClipReferences(icafName.c_str());

	if (m_pEditorTabs->currentIndex() != m_transitionEditorTab)
	{
		m_wndTransitionEditorPage.ClearSequence();
	}
}

void CMannequinDialog::UpdateForFragment()
{
	const std::vector<FragmentID>& fragmentIDs = FragmentBrowser()->GetFragmentIDs();
	CRY_ASSERT(fragmentIDs.size());

	if (fragmentIDs.empty() || fragmentIDs[0] == FRAGMENT_ID_INVALID)
	{
		StopEditingFragment();
	}
	else
	{
		std::vector<string> tags;
		FragmentBrowser()->GetSelectedNodeTexts(tags);

		const char* fragmentName = m_contexts.m_controllerDef->m_fragmentIDs.GetTagName(fragmentIDs[0]);
		string title;
		if (!tags.empty())
			title.Format("Fragment Editor : %s [%s]", fragmentName, tags[0].c_str());
		m_pEditorTabs->setTabText(m_fragmentEditorTab, QString::fromUtf8(title.c_str()));

		// Combine name for tag property window
		title = "";
		const char* prevFragmentName = nullptr;
		for (size_t i = 0; i < fragmentIDs.size() && i < tags.size() && i < 3; ++i)
		{
			if (i != 0)
				title += ", ";

			const char* fragmentName = m_contexts.m_controllerDef->m_fragmentIDs.GetTagName(fragmentIDs[i]);
			if (!prevFragmentName || strcmp(fragmentName, prevFragmentName))
				title += fragmentName;

			title += " [" + tags[i] + "]";

			prevFragmentName = fragmentName;
		}
		if (fragmentIDs.size() > 3)
			title += "...";
		m_wndTagsPanel->SetTitle(title.c_str());

		m_wndTagsPanel->setEnabled(true);

		m_wndFragmentEditorPage.UpdateSelectedFragment();
	}
}

void CMannequinDialog::OnMenuLoadPreviewFile()
{
	HelperQtWindowSetInactiveRAII qt_window;

	const bool canDiscardChanges = CheckChangedData();
	if (!canDiscardChanges)
	{
		return;
	}

	const string folder = PathUtil::Make(PathUtil::GetGameFolder(), "Animations/Mannequin/Preview/");
	CFileUtil::CreateDirectory(folder.c_str());
	string filename;

	const char* setupFileFilter = "Setup XML Files (*.xml)|*.xml";

	const bool userSelectedPreviewFile = CFileUtil::SelectSingleFile(EFILE_TYPE_ANY, filename, setupFileFilter, folder.c_str());
	if (!userSelectedPreviewFile)
	{
		return;
	}

	LoadNewPreviewFile(filename.c_str());
	RefreshAndActivateErrorReport();
	if (!m_wndErrorReport->HasErrors())
	{
		ShowFragmentEditor();
	}
}

void CMannequinDialog::OnContexteditor()
{
	CMannContextEditorDialog dialog;
	dialog.DoModal();

	// Brute force approach for the time being.
	SavePreviewFile(m_contexts.previewFilename);
}

void CMannequinDialog::OnAnimDBEditor()
{
	CRY_ASSERT(FragmentBrowser());
	const int scopeContextId = FragmentBrowser()->GetScopeContextId();
	if (scopeContextId < 0 || m_contexts.m_contextData.size() <= scopeContextId)
	{
		return;
	}

	IAnimationDatabase* const pAnimDB = m_contexts.m_contextData[scopeContextId].database;
	if (pAnimDB == NULL)
	{
		return;
	}

	CMannAnimDBEditorDialog dialog(pAnimDB);
	dialog.DoModal();
}

void CMannequinDialog::OnTagDefinitionEditor()
{
	const string filename(m_contexts.previewFilename);
	CMannTagDefEditorDialog dialog(QString::fromLocal8Bit(PathUtil::GetFile(filename).c_str()));
	dialog.DoModal();

	// ensure fragment browser is updated if tags were deleted
	FragmentBrowser()->RebuildAll();
}

void CMannequinDialog::ReloadContextEntities()
{
	// Brute force approach for the time being.
	LoadNewPreviewFile(m_contexts.previewFilename);
}

void CMannequinDialog::ClearContextEntities()
{
	for (uint32 editorModeId = 0; editorModeId < eMEM_Max; ++editorModeId)
	{
		for (SScopeContextData& scopeContext : m_contexts.m_contextData)
		{
			SScopeContextViewData& contextViewData = scopeContext.viewData[editorModeId];
			if (contextViewData.entity)
			{
				gEnv->pEntitySystem->RemoveEntity(contextViewData.entity->GetId());
				contextViewData.entity = nullptr;
			}
		}

		m_contexts.viewData[editorModeId].m_pEntity = nullptr;
	}

	m_contexts.m_contextData.clear();
	m_contexts.m_scopeData.clear();
	m_contexts.backgroundProps.clear();
}

void CMannequinDialog::ClearContextViewData()
{
	for (uint32 em = 0; em < eMEM_Max; em++)
	{
		SAFE_RELEASE(m_contexts.viewData[em].m_pActionController);
		SAFE_DELETE(m_contexts.viewData[em].m_pAnimContext);

		for (uint32 i = 0; i < m_contexts.m_contextData.size(); i++)
		{
			SScopeContextData& context = m_contexts.m_contextData[i];
			SAFE_RELEASE(context.viewData[em].m_pActionController);
			SAFE_DELETE(context.viewData[em].m_pAnimContext);
		}
	}

	CMannequinModelViewport* pViewport;
	pViewport = m_wndFragmentEditorPage.ModelViewport();
	if (pViewport)
	{
		m_wndFragmentEditorPage.ModelViewport()->SetActionController(nullptr);
	}
	pViewport = m_wndTransitionEditorPage.ModelViewport();
	if (pViewport)
	{
		m_wndTransitionEditorPage.ModelViewport()->SetActionController(nullptr);
	}
	pViewport = m_wndPreviewerPage.ModelViewport();
	if (pViewport)
	{
		m_wndPreviewerPage.ModelViewport()->SetActionController(nullptr);
	}
}

void CMannequinDialog::SetKeyProperty(const char* propertyName, const char* propertyValue)
{
	if (m_wndFragmentEditorPage.KeyProperties())
	{
		m_wndFragmentEditorPage.KeyProperties()->SetVarValue(propertyName, propertyValue);
	}
}

void CMannequinDialog::PopulateTagList()
{
	const std::vector<FragmentID>& fragmentIDs = FragmentBrowser()->GetFragmentIDs();
	CRY_ASSERT(fragmentIDs.size());
	if (m_tagControlsVec.size() != fragmentIDs.size())
		m_tagControlsVec.resize(fragmentIDs.size());

	if (m_fragTagControlsVec.size() != fragmentIDs.size())
		m_fragTagControlsVec.resize(fragmentIDs.size());

	bool bUpdateLast = false;
	if (m_lastFragTagDefVec.size() != fragmentIDs.size())
	{
		bUpdateLast = true;
		m_lastFragTagDefVec.resize(fragmentIDs.size(), nullptr);
	}

	for (size_t i = 0; i < fragmentIDs.size(); ++i)
	{
		const CTagDefinition* tagDef = (fragmentIDs[i] != FRAGMENT_ID_INVALID) ? m_contexts.m_controllerDef->GetFragmentTagDef(fragmentIDs[i]) : NULL;
		if (!bUpdateLast && m_lastFragTagDefVec[i] != tagDef)
			bUpdateLast = true;
		m_lastFragTagDefVec[i] = tagDef;
	}

	if (!bUpdateLast && m_tagControlsVec.size() > 0 && m_tagControlsVec[0].m_tagDef != &m_contexts.viewData[eMEM_FragmentEditor].m_pAnimContext->state.GetDef())
		bUpdateLast = true;

	if (!bUpdateLast)
		return;

	m_wndTagsPanel->DeleteVars();
	if (m_tagVarsVec.size() != fragmentIDs.size())
	{
		size_t tagVarsVecSizeOld = m_tagVarsVec.size();
		m_tagVarsVec.resize(fragmentIDs.size());
		for (size_t i = tagVarsVecSizeOld; i < m_tagVarsVec.size(); ++i)
		{
			m_tagVarsVec[i].reset(new CVarBlock());
		}
	}

	for (size_t i = 0; i < fragmentIDs.size(); ++i)
	{
		FragmentID fragID = fragmentIDs[i];
		const CTagDefinition* tagDef = (fragID != FRAGMENT_ID_INVALID) ? m_contexts.m_controllerDef->GetFragmentTagDef(fragID) : nullptr;

		m_tagVarsVec[i]->DeleteAllVariables();
		m_tagControlsVec[i].Init(m_tagVarsVec[i], m_contexts.viewData[eMEM_FragmentEditor].m_pAnimContext->state.GetDef());

		if (tagDef)
		{
			m_fragTagControlsVec[i].Init(m_tagVarsVec[i], *tagDef);
		}

		if (fragmentIDs.size() == 1)
		{
			m_wndTagsPanel->SetVarBlock(m_tagVarsVec[i].get(), functor(*this, &CMannequinDialog::OnInternalVariableChange));
		}
		else
		{
			m_wndTagsPanel->AddVars(m_tagVarsVec[i].get(), functor(*this, &CMannequinDialog::OnInternalVariableChange));
		}
	}

	SetTagStateOnCtrl();
}

void CMannequinDialog::OnInternalVariableChange(IVariable* pVar)
{
	if (!m_bRefreshingTagCtrl)
	{
		std::vector<SFragTagState> tagStates;
		GetTagStateFromCtrl(tagStates);

		m_wndFragmentEditorPage.TrackPanel()->FlushChanges();

		Previewer()->SetUIFromHistory();
		TransitionEditor()->SetUIFromHistory();
		FragmentBrowser()->SetTagState(tagStates);

		m_wndFragmentEditorPage.UpdateSelectedFragment();

		UpdateForFragment();
	}
}

void CMannequinDialog::SetTagStateOnCtrl()
{
	m_bRefreshingTagCtrl = true;

	const std::vector<FragmentID>& fragmentIDs = FragmentBrowser()->GetFragmentIDs();
	CRY_ASSERT(fragmentIDs.size());
	CRY_ASSERT(m_tagControlsVec.size() == fragmentIDs.size());
	CRY_ASSERT(m_fragTagControlsVec.size() == fragmentIDs.size());

	const std::vector<SFragTagState>& tagStates = FragmentBrowser()->GetFragmentTagStates();
	for (size_t i = 0; i < tagStates.size(); ++i)
	{
		m_tagControlsVec[i].Set(tagStates[i].globalTags);
		if (m_lastFragTagDefVec[i])
		{
			m_fragTagControlsVec[i].Set(tagStates[i].fragmentTags);
		}
	}
	m_bRefreshingTagCtrl = false;
}

void CMannequinDialog::GetTagStateFromCtrl(std::vector<SFragTagState>& outFragTagStates) const
{
	const std::vector<FragmentID>& fragmentIDs = FragmentBrowser()->GetFragmentIDs();
	CRY_ASSERT(fragmentIDs.size());
	CRY_ASSERT(m_tagControlsVec.size() == fragmentIDs.size());
	CRY_ASSERT(m_fragTagControlsVec.size() == fragmentIDs.size());

	for (size_t i = 0; i < fragmentIDs.size(); ++i)
	{
		SFragTagState ret;
		ret.globalTags = m_tagControlsVec[i].Get();
		if (m_lastFragTagDefVec[i])
		{
			ret.fragmentTags = m_fragTagControlsVec[i].Get();
		}
		outFragTagStates.push_back(ret);
	}
}

void CMannequinDialog::LoadMannequinFolder()
{
	// Load all files from the mannequin folder
	IMannequin& mannequinSys = gEnv->pGameFramework->GetMannequinInterface();

	// Animation databases
	CFileUtil::FileArray adbFiles;
	CFileUtil::ScanDirectory(MANNEQUIN_FOLDER, "*.adb", adbFiles);
	for (CFileUtil::FileArray::const_iterator itAdbs = adbFiles.begin(); itAdbs != adbFiles.end(); ++itAdbs)
	{
		mannequinSys.GetAnimationDatabaseManager().Load(MANNEQUIN_FOLDER + itAdbs->filename);
	}

	// XMLs: can be tag definitions or controller definition files
	CFileUtil::FileArray xmlFiles;
	CFileUtil::ScanDirectory(MANNEQUIN_FOLDER, "*.xml", xmlFiles);
	for (CFileUtil::FileArray::const_iterator itXmls = xmlFiles.begin(); itXmls != xmlFiles.end(); ++itXmls)
	{
		const CTagDefinition* pTagDef = mannequinSys.GetAnimationDatabaseManager().LoadTagDefs(MANNEQUIN_FOLDER + itXmls->filename, true);
		if (!pTagDef)
		{
			// Failed to load as a tag definition: try as a controller definition file
			mannequinSys.GetAnimationDatabaseManager().LoadControllerDef(MANNEQUIN_FOLDER + itXmls->filename);
		}
	}
}

void CMannequinDialog::RefreshAndActivateErrorReport()
{
	ShowErrorReport();

	m_wndErrorReport->Refresh();
}

void CMannequinDialog::OnFragmentBrowserScopeContextChanged()
{
	UpdateAnimationDBEditorMenuItemEnabledState();
}

void CMannequinDialog::UpdateAnimationDBEditorMenuItemEnabledState()
{
	const auto it = m_menuActions.find(ID_FILE_ANIMDBEDITOR);
	if (it != m_menuActions.end())
	{
		CRY_ASSERT(FragmentBrowser());
		const int scopeContextId = FragmentBrowser()->GetScopeContextId();

		const bool validScopeContextId = scopeContextId >= 0 && static_cast<size_t>(scopeContextId) < m_contexts.m_contextData.size();
		const IAnimationDatabase* const pAnimDB = validScopeContextId ? m_contexts.m_contextData[scopeContextId].database : NULL;

		it->second->setEnabled(pAnimDB != NULL);
	}
}

void CMannequinDialog::EnableContextEditor(bool enable)
{
	const auto it = m_menuActions.find(ID_FILE_CONTEXTEDITOR);
	if (it != m_menuActions.end())
	{
		it->second->setEnabled(enable);
	}
}

namespace MannequinInfoHelper
{
struct SAnimAssetReportData
{
	SAnimAssetReportData() : szBspace(""){}
	SAnimAssetReport assetReport;
	const char*      szBspace;
};
typedef std::vector<SAnimAssetReportData> TAnimAssetsList;
struct SAnimAssetCollector
{
	SAnimAssetCollector(IAnimationSet& _animSet) : animSet(_animSet){}
	TAnimAssetsList assetList;
	IAnimationSet&  animSet;
};

void OnAnimAssetReport(const SAnimAssetReport& animAssetReport, void* const pCallbackData)
{
	SAnimAssetCollector* const pCollector = static_cast<SAnimAssetCollector*>(pCallbackData);
	SAnimAssetReportData reportData;
	reportData.assetReport = animAssetReport;
	pCollector->assetList.push_back(reportData);

	// Also register sub-animations (i.e. examples within blend-spaces)
	DynArray<int> subAnimIDs;
	pCollector->animSet.GetSubAnimations(subAnimIDs, animAssetReport.animID);
	const uint32 numSubAnims = subAnimIDs.size();
	for (uint32 itSubAnims = 0; itSubAnims < numSubAnims; ++itSubAnims)
	{
		const int subAnimID = subAnimIDs[itSubAnims];
		SAnimAssetReportData subReportData;
		subReportData.szBspace = reportData.assetReport.pAnimPath;
		subReportData.assetReport.animID = subAnimID;
		subReportData.assetReport.pAnimName = pCollector->animSet.GetNameByAnimID(subAnimID);
		subReportData.assetReport.pAnimPath = pCollector->animSet.GetFilePathByID(subAnimID);
		pCollector->assetList.push_back(subReportData);
	}
}

void ListUsedAnimationsHeader(FILE* pFile)
{
	assert(pFile);

	fprintf(pFile, "Animation Name,");
	fprintf(pFile, "Blend-space,");
	fprintf(pFile, "Animation Path,");
	fprintf(pFile, "Skeleton Path,");
	fprintf(pFile, "Animation Events Path,");
	fprintf(pFile, "Animation Database Path,");
	fprintf(pFile, "Fragment Name,");
	fprintf(pFile, "Fragment TagState,");
	fprintf(pFile, "Destination Fragment Name,");
	fprintf(pFile, "Destination Fragment TagState,");
	fprintf(pFile, "Option Index,");
	fprintf(pFile, "Preview File Path");
	fprintf(pFile, "\n");
}

void ListUsedAnimations(FILE* pFile, const SMannequinContexts& contexts)
{
	assert(pFile);

	const size_t scopeContextDataCount = contexts.m_contextData.size();
	for (size_t contextDataIndex = 0; contextDataIndex < scopeContextDataCount; ++contextDataIndex)
	{
		const SScopeContextData& scopeContextData = contexts.m_contextData[contextDataIndex];
		IAnimationDatabase* pAnimationDatabase = scopeContextData.database;
		IAnimationSet* pAnimationSet = scopeContextData.animSet;
		ICharacterInstance* pCharacterInstance = scopeContextData.viewData[eMEM_FragmentEditor].charInst.get();

		if (pAnimationDatabase == NULL || pAnimationSet == NULL || pCharacterInstance == NULL)
		{
			continue;
		}

		SAnimAssetCollector animAssetCollector(*pAnimationSet);
		pAnimationDatabase->EnumerateAnimAssets(pAnimationSet, &OnAnimAssetReport, &animAssetCollector);

		for (size_t i = 0; i < animAssetCollector.assetList.size(); ++i)
		{
			const SAnimAssetReport& animAssetReport = animAssetCollector.assetList[i].assetReport;

			fprintf(pFile, "%s,", animAssetReport.pAnimName);

			fprintf(pFile, "%s,", animAssetCollector.assetList[i].szBspace);

			fprintf(pFile, "%s,", animAssetReport.pAnimPath ? animAssetReport.pAnimPath : "");

			const char* const modelPath = pCharacterInstance->GetIDefaultSkeleton().GetModelFilePath();
			fprintf(pFile, "%s,", modelPath);

			const char* const animEventsFile = pCharacterInstance->GetModelAnimEventDatabase();
			fprintf(pFile, "%s,", animEventsFile ? animEventsFile : "");

			const char* const animationDatabasePath = pAnimationDatabase->GetFilename();
			fprintf(pFile, "%s,", animationDatabasePath);

			const char* const fragmentName = scopeContextData.database->GetFragmentDefs().GetTagName(animAssetReport.fragID);
			fprintf(pFile, "%s,", fragmentName);

			char tagList[512];
			MannUtils::FlagsToTagList(tagList, arraysize(tagList), animAssetReport.tags, animAssetReport.fragID, *contexts.m_controllerDef, "");
			fprintf(pFile, "%s,", tagList);

			const char* const fragmentNameTo = animAssetReport.fragIDTo != FRAGMENT_ID_INVALID ? scopeContextData.database->GetFragmentDefs().GetTagName(animAssetReport.fragIDTo) : "";
			fprintf(pFile, "%s,", fragmentNameTo);

			char tagListTo[512] = { 0 };
			if (animAssetReport.fragIDTo != FRAGMENT_ID_INVALID)
			{
				MannUtils::FlagsToTagList(tagList, arraysize(tagList), animAssetReport.tagsTo, animAssetReport.fragIDTo, *contexts.m_controllerDef, "");
			}
			fprintf(pFile, "%s,", tagListTo);

			fprintf(pFile, "%d,", animAssetReport.fragOptionID);

			fprintf(pFile, "%s", contexts.previewFilename.c_str());

			fprintf(pFile, "\n");
		}
	}
}
}

void CMannequinDialog::OnToolsListUsedAnimations()
{
	string outputFilename = "MannequinUsedAnimations.csv";
	const char* saveFilters = "CSV Files (*.csv)|*.csv||";
	const bool userSaveOk = CFileUtil::SelectSaveFile(saveFilters, "csv", PathUtil::GetGameFolder().c_str(), outputFilename);
	if (!userSaveOk)
	{
		return;
	}

	CWaitProgress waitProgress("Gathering list of used animations");

	FILE* pFile = fopen(outputFilename.c_str(), "wt");
	if (pFile == NULL)
	{
		return;
	}

	MannequinInfoHelper::ListUsedAnimationsHeader(pFile);

	std::vector<string> previewFiles;
	const char* const filePattern = "*.xml";

	SDirectoryEnumeratorHelper dirHelper;
	dirHelper.ScanDirectoryRecursive("", "Animations/Mannequin/Preview/", filePattern, previewFiles);

	const size_t previewFileCount = previewFiles.size();
	for (size_t previewFileIndex = 0; previewFileIndex < previewFileCount; ++previewFileIndex)
	{
		const bool continueProcessing = waitProgress.Step((previewFileIndex * 100) / previewFileCount);
		if (!continueProcessing)
		{
			break;
		}

		const string& previewFile = previewFiles[previewFileIndex];
		const bool previewFileLoadSuccess = InitialiseToPreviewFile(previewFile.c_str());
		if (previewFileLoadSuccess)
		{
			MannequinInfoHelper::ListUsedAnimations(pFile, m_contexts);
		}
	}

	LoadNewPreviewFile(NULL); // Make the last loaded preview file valid

	fclose(pFile);
}

void CMannequinDialog::OnToolsListUsedAnimationsForCurrentPreview()
{
	string outputFilename;
	outputFilename.Append("MannequinUsedAnimations_");
	outputFilename.Append(PathUtil::GetFileName(m_contexts.previewFilename).c_str());
	outputFilename.Append(".csv");
	const char* saveFilters = "CSV Files (*.csv)|*.csv||";
	const bool userSaveOk = CFileUtil::SelectSaveFile(saveFilters, "csv", PathUtil::GetGameFolder().c_str(), outputFilename);
	if (!userSaveOk)
	{
		return;
	}

	CWaitProgress waitProgress("Gathering list of used animations");

	FILE* pFile = fopen(outputFilename.c_str(), "wt");
	if (pFile == NULL)
	{
		return;
	}

	MannequinInfoHelper::ListUsedAnimationsHeader(pFile);
	MannequinInfoHelper::ListUsedAnimations(pFile, m_contexts);

	fclose(pFile);
}

void CMannequinDialog::EnableMenuCommand(uint32 commandId, bool enable)
{
	const auto it = m_menuActions.find(commandId);
	if (it != m_menuActions.end())
	{
		it->second->setEnabled(enable);
	}
}
