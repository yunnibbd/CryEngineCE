#include "Window.h"

#include "GRoot.h"

namespace Cry::FairyGUI
{
CGWindow::CGWindow(CUIContext& context)
	: CGComponent(context, EObjectType::Component)
{
	SetVisible(false);
}

void CGWindow::CenterOn(const CGRoot& root)
{
	SetPosition((root.Size().x - Size().x) * 0.5f, (root.Size().y - Size().y) * 0.5f);
}

void CGWindow::Show(CGRoot& root, bool modal)
{
	root.ShowWindow(*this, modal);
}

void CGWindow::Hide()
{
	if (CGRoot* pRoot = CGRoot::FindFor(this)) pRoot->HideWindow(*this);
	else SetVisible(false);
}
}
