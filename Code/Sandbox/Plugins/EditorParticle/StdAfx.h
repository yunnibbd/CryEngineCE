// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/Project/CryModuleDefs.h>
#include <CryCore/Platform/platform.h>

#include "EditorCommon.h"
#include "IEditor.h"
#include "IPlugin.h"
#include <Cry3DEngine/I3DEngine.h>
#include <CryRenderer/IRenderer.h>
#include <CryParticleSystem/IParticles.h>
#include <CryParticleSystem/IParticlesPfx2.h>
#include "Expected.h"

#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QAction>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsItem>
#include <QGraphicsLinearLayout>
#include <QGraphicsGridLayout>
#include <QGraphicsWidget>
#include <QGraphicsProxyWidget>
#include <QGraphicsSceneEvent>
#include <QPainter>
#include <QStyleOption>
#include <QMenu>
#include <QVariant>
#include <QTextCursor>
#include <QDrag>
#include <QMimeData>
#include <QClipboard>
#include <QBoxLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushbutton>
#include <QToolButton>
#include <QCheckBox>
#include <QLineEdit>
#include <QSpacerItem>
#include <QSplitter>
#include <QFileDialog>

#include "QtUtil.h"
#include "QtViewPane.h"
#include "Serialization.h"
#include "UndoStack.h"

#include <Serialization/QPropertyTreeLegacy/QPropertyTreeLegacy.h>
#include "IResourceSelectorHost.h"

IEditor*               GetIEditor();
pfx2::IParticleSystem* GetParticleSystem();
