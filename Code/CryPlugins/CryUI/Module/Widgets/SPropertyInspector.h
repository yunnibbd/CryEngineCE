#pragma once

#include "Framework/SCompoundWidget.h"
#include "Core/UIStyle.h"

#include "Widgets/SVerticalBox.h"
#include "Widgets/SHorizontalBox.h"
#include "Widgets/SBorder.h"
#include "Widgets/STextBlock.h"
#include "Widgets/SCheckBox.h"
#include "Widgets/SSlider.h"
#include "Widgets/SScrollBox.h"
#include "Widgets/SEditableText.h"

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <algorithm>
#include <cstdio>

namespace CryUI
{

enum class EPropertyType
{
	Bool,
	Float,
	String
};

struct SPropertyItem
{
	std::string name;
	EPropertyType type = EPropertyType::String;

	bool boolValue = false;

	float floatValue = 0.0f;
	float minValue = 0.0f;
	float maxValue = 1.0f;
	float stepValue = 0.01f;

	std::string stringValue;
};

struct SInspectableObject
{
	std::string displayName;
	std::vector<SPropertyItem> properties;
};

class SPropertyInspector : public SCompoundWidget
{
public:
	SPropertyInspector()
	{
		m_theme = FUITheme::MakeDarkTheme();
		Rebuild();
	}

	void ApplyTheme(const FUITheme& theme)
	{
		m_theme = theme;
		Rebuild();
	}

	void SetObject(const std::shared_ptr<SInspectableObject>& object)
	{
		m_object = object;
		Rebuild();
	}

	std::shared_ptr<SInspectableObject> GetObject() const
	{
		return m_object;
	}

private:
	void Rebuild()
	{
		auto root = MakeShared<SVerticalBox>();

		// 标题
		{
			auto title = MakeShared<STextBlock>();
			title->SetText("Inspector");
			title->ApplyStyle(m_theme.defaultText);
			title->SetFontSize(22.0f);

			root->AddSlot(
				title,
				FMargin(0.0f, 0.0f, 0.0f, 12.0f),
				EVerticalBoxSizeRule::Auto);
		}

		// 当前对象名
		{
			auto objectNameBorder = MakeShared<SBorder>();
			objectNameBorder->ApplyStyle(m_theme.panelBorder);
			objectNameBorder->SetPadding(FMargin(8.0f));
			objectNameBorder->SetBackgroundColor(FColor(0.12f, 0.12f, 0.16f, 0.96f));

			auto objectName = MakeShared<STextBlock>();
			objectName->ApplyStyle(m_theme.defaultText);
			objectName->SetFontSize(18.0f);

			if (m_object)
			{
				objectName->SetText(m_object->displayName);
			}
			else
			{
				objectName->SetText("No selection");
			}

			objectNameBorder->SetChild(objectName);

			root->AddSlot(
				objectNameBorder,
				FMargin(0.0f, 0.0f, 0.0f, 12.0f),
				EVerticalBoxSizeRule::Auto,
				1.0f,
				36.0f);
		}

		if (!m_object)
		{
			auto emptyText = MakeShared<STextBlock>();
			emptyText->SetText("Select an item in the tree to inspect its properties.");
			emptyText->ApplyStyle(m_theme.defaultText);
			emptyText->SetFontSize(18.0f);

			root->AddSlot(
				emptyText,
				FMargin(0.0f),
				EVerticalBoxSizeRule::Auto);
		}
		else
		{
			auto propertyList = MakeShared<SVerticalBox>();

			for (size_t i = 0; i < m_object->properties.size(); ++i)
			{
				propertyList->AddSlot(
					CreatePropertyRow(static_cast<int>(i)),
					FMargin(0.0f, 0.0f, 0.0f, 8.0f),
					EVerticalBoxSizeRule::Auto,
					1.0f,
					GetRowHeightForProperty(m_object->properties[i]));
			}

			auto scrollBox = MakeShared<SScrollBox>();
			scrollBox->ApplyStyle(m_theme.scrollBar);
			scrollBox->SetWheelScrollAmount(36.0f);
			scrollBox->SetPageScrollFraction(0.9f);
			scrollBox->SetReserveScrollbarSpace(true);
			scrollBox->SetChild(propertyList);

			root->AddSlot(
				scrollBox,
				FMargin(0.0f),
				EVerticalBoxSizeRule::Fill,
				1.0f);
		}

		SetChild(root);

		// 如果 Inspector 已经在界面中，重建后立即重新布局
		if (m_geometry.size.x > 0.0f && m_geometry.size.y > 0.0f)
		{
			Arrange(m_geometry);
		}
	}

	float GetRowHeightForProperty(const SPropertyItem& prop) const
	{
		switch (prop.type)
		{
		case EPropertyType::Bool:
			return 32.0f;
		case EPropertyType::Float:
			return 36.0f;
		case EPropertyType::String:
			return 36.0f;
		default:
			return 36.0f;
		}
	}

	TSharedPtr<SWidget> CreatePropertyRow(int propertyIndex)
	{
		const SPropertyItem& prop = m_object->properties[propertyIndex];

		auto rowBorder = MakeShared<SBorder>();
		rowBorder->ApplyStyle(m_theme.panelBorder);
		rowBorder->SetPadding(FMargin(8.0f));
		rowBorder->SetBackgroundColor(FColor(0.14f, 0.14f, 0.18f, 0.95f));
		rowBorder->SetBorderColor(FColor(0.28f, 0.28f, 0.34f, 1.0f));

		auto row = MakeShared<SHorizontalBox>();

		// 左侧属性名
		{
			auto nameText = MakeShared<STextBlock>();
			nameText->SetText(prop.name);
			nameText->ApplyStyle(m_theme.defaultText);
			nameText->SetFontSize(18.0f);

			row->AddSlot(
				nameText,
				FMargin(0.0f, 0.0f, 12.0f, 0.0f),
				EHorizontalBoxSizeRule::Auto,
				1.0f,
				140.0f);
		}

		// 右侧编辑器
		row->AddSlot(
			CreateEditorWidget(propertyIndex),
			FMargin(0.0f),
			EHorizontalBoxSizeRule::Fill,
			1.0f);

		rowBorder->SetChild(row);
		return rowBorder;
	}

	TSharedPtr<SWidget> CreateEditorWidget(int propertyIndex)
	{
		SPropertyItem& prop = m_object->properties[propertyIndex];

		switch (prop.type)
		{
		case EPropertyType::Bool:
			return CreateBoolEditor(propertyIndex);

		case EPropertyType::Float:
			return CreateFloatEditor(propertyIndex);

		case EPropertyType::String:
			return CreateStringEditor(propertyIndex);

		default:
			break;
		}

		auto text = MakeShared<STextBlock>();
		text->SetText("Unsupported");
		text->ApplyStyle(m_theme.defaultText);
		return text;
	}

	TSharedPtr<SWidget> CreateBoolEditor(int propertyIndex)
	{
		SPropertyItem& prop = m_object->properties[propertyIndex];

		auto checkBox = MakeShared<SCheckBox>();
		checkBox->ApplyStyle(m_theme.checkBox);
		checkBox->SetChecked(prop.boolValue);

		auto stateText = MakeShared<STextBlock>();
		stateText->SetText(prop.boolValue ? "True" : "False");
		stateText->ApplyStyle(m_theme.checkBox.textStyle);
		checkBox->SetChild(stateText);

		checkBox->SetOnCheckStateChanged([this, propertyIndex, stateText](bool checked)
			{
				if (!m_object || propertyIndex < 0 || propertyIndex >= static_cast<int>(m_object->properties.size()))
					return;

				m_object->properties[propertyIndex].boolValue = checked;
				stateText->SetText(checked ? "True" : "False");
			});

		return checkBox;
	}

	TSharedPtr<SWidget> CreateFloatEditor(int propertyIndex)
	{
		SPropertyItem& prop = m_object->properties[propertyIndex];

		auto row = MakeShared<SHorizontalBox>();

		auto slider = MakeShared<SSlider>();
		slider->ApplyStyle(m_theme.slider);
		slider->SetRange(prop.minValue, prop.maxValue);
		slider->SetStepSize(prop.stepValue);
		slider->SetKeyboardStep(prop.stepValue > 0.0f ? prop.stepValue : 0.1f);
		slider->SetValue(prop.floatValue);

		auto valueText = MakeShared<STextBlock>();
		valueText->ApplyStyle(m_theme.defaultText);
		valueText->SetFontSize(18.0f);

		{
			char buffer[64];
			std::snprintf(buffer, sizeof(buffer), "%.2f", prop.floatValue);
			valueText->SetText(buffer);
		}

		slider->SetOnValueChanged([this, propertyIndex, valueText](float value)
			{
				if (!m_object || propertyIndex < 0 || propertyIndex >= static_cast<int>(m_object->properties.size()))
					return;

				m_object->properties[propertyIndex].floatValue = value;

				char buffer[64];
				std::snprintf(buffer, sizeof(buffer), "%.2f", value);
				valueText->SetText(buffer);
			});

		row->AddSlot(
			slider,
			FMargin(0.0f, 0.0f, 8.0f, 0.0f),
			EHorizontalBoxSizeRule::Fill,
			1.0f);

		row->AddSlot(
			valueText,
			FMargin(0.0f),
			EHorizontalBoxSizeRule::Auto,
			1.0f,
			70.0f);

		return row;
	}

	TSharedPtr<SWidget> CreateStringEditor(int propertyIndex)
	{
		SPropertyItem& prop = m_object->properties[propertyIndex];

		auto edit = MakeShared<SEditableText>();
		edit->SetText(prop.stringValue);
		edit->SetPlaceholderText("");
		edit->SetFontSize(18.0f);

		edit->SetOnTextChanged([this, propertyIndex](const std::string& text)
			{
				if (!m_object || propertyIndex < 0 || propertyIndex >= static_cast<int>(m_object->properties.size()))
					return;

				m_object->properties[propertyIndex].stringValue = text;
			});

		return edit;
	}

private:
	FUITheme m_theme;
	std::shared_ptr<SInspectableObject> m_object;
};

}