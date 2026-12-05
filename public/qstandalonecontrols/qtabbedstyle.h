//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef QTABBEDSTYLE_H
#define QTABBEDSTYLE_H

#ifdef _WIN32
#pragma once
#endif


#include "QtGui/QtGui"

//------------------------------------------------------------------------------

class CQTabbedStyle : public QWindowsXPStyle
{
	Q_OBJECT
	typedef QWindowsXPStyle BaseClass;

public:
	CQTabbedStyle();
	virtual ~CQTabbedStyle();

	void LoadImagesAfterPathsAreKnown();
	
	static void PaintSplitterHandle( QPainter &painter, Qt::Orientation orientation, QRect &rect );
	static QString GetTreeViewStyleSheetSoDragDropWorks_HACK( const QString &classname );

	virtual int styleHint ( StyleHint hint, const QStyleOption *pOption = 0, const QWidget *pWidget = 0, QStyleHintReturn *pReturnData = 0 ) const;

public:
	void polish(QPalette &palette);
	void polish(QWidget *pWidget);
	void polish( QApplication *pApplication );

	void unpolish(QWidget *pWidget);
	
	int pixelMetric(PixelMetric which, const QStyleOption *pOption,	const QWidget *pWidget = 0) const;
	
	void drawPrimitive(PrimitiveElement which, const QStyleOption *pOption, QPainter *pPainter,	const QWidget *pWidget = 0) const;
	void drawControl ( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget = 0 ) const;
	void drawComplexControl(ComplexControl which, const QStyleOptionComplex *pOption, QPainter *pPainter, const QWidget *pWidget = 0) const;

	QRect subElementRect(SubElement sr, const QStyleOption *pOption, const QWidget *pWidget) const;
	QRect subControlRect(ComplexControl whichControl, const QStyleOptionComplex *pOption, SubControl whichSubControl, const QWidget *pWidget = 0) const;

protected:
	void DrawLineEditFocus( QPainter *pPainter, const QRect &rect ) const;

	void DrawPanelLineEdit( PrimitiveElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget ) const;

	void DrawIndicatorBranch( PrimitiveElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget) const;
	void DrawIndicatorCheckBox( PrimitiveElement which,	const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget) const;
	void DrawIndicatorRadioButton( PrimitiveElement which,	const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget) const;

	void DrawMenuItem( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget, const QBrush &buttonBrush ) const;
	void DrawControlWithButtonBrush( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget, const QBrush &buttonBrush ) const;
	void DrawPushButtonBevel( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget ) const;
	void DrawPushButtonLabel( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget ) const;
	void DrawHeaderSection( ControlElement nWhich, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget) const;
	void DrawHeaderLabel( ControlElement nWhich, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget) const;
	void DrawSplitter( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget ) const;
	void DrawScrollBarControl( ControlElement which, const QStyleOption *pOption, QPainter *pPainter, const QWidget *pWidget ) const;

	void DrawToolButton( ComplexControl which, const QStyleOptionComplex *pOption, QPainter *pPainter, const QWidget *pWidget ) const;	
	void DrawComboBox( ComplexControl which, const QStyleOptionComplex *pOption, QPainter *pPainter, const QWidget *pWidget ) const;
	void DrawSpinBox( ComplexControl which, const QStyleOptionComplex *pOption, QPainter *pPainter, const QWidget *pWidget ) const;
	
protected:
	QLinearGradient m_SelectionGradient;
	QLinearGradient m_MenuGradient;
	QLinearGradient m_MenuBarGradient;

	QPalette m_StylePalette;

	QIcon m_PushButtonIcon;
	QIcon m_FlatPushButtonIcon;
	QIcon m_TabBarTabIcon;
	QIcon m_CheckBoxIcon;
	QIcon m_RadioButtonIcon;

	QIcon m_ArrowLeftIcon;
	QIcon m_ArrowRightIcon;
	QIcon m_ArrowUpIcon;
	QIcon m_ArrowDownIcon;

	QIcon m_IndicatorBranchOpenIcon;
	QSize m_IndicatorBranchOpenSize;

public:
	static QColor GetBaseColor() { return s_cBase; }
	static QColor s_cBase;
		
	static QColor GetWindowBackgroundColor() { return s_cWindowBackground; }
	static QColor s_cWindowBackground;
	static QColor GetButtonColor() { return s_cButton; }
	static QColor s_cButton;
	static QColor GetScrollBarBackgroundColor() { return s_cScrollbarBackground; }
	static QColor s_cScrollbarBackground;
	static QColor GetFlatSelectionColor() { return s_cFlatSelection; }
	static QColor s_cFlatSelection;
	static QColor GetLighterLineColor() { return s_cLighterLine; }
	static QColor s_cLighterLine;
	static QColor GetUpperLineColor() { return s_cUpperLine; }
	static QColor s_cUpperLine;
	static QColor GetLowerLineColor() { return s_cLowerLine; }
	static QColor s_cLowerLine;
	static QColor GetDarkSplitterColor() { return s_cDarkSplitter; }
	static QColor s_cDarkSplitter;
	static QColor GetInnerHighlightColor() { return s_cInnerHighlight; }
	static QColor s_cInnerHighlight;

	static QColor GetNormalTextColor() { return s_cNormalText; }
	static QColor s_cNormalText;
	static QColor GetRedColor() { return s_cRed; }
	static QColor s_cRed;
	static QColor GetBlueColor() { return s_cBlue; }
	static QColor s_cBlue;
	static QColor GetGreenColor() { return s_cGreen; }
	static QColor s_cGreen;
	static QColor GetBlackColor() { return s_cBlack; }
	static QColor s_cBlack;

	static QColor GetHeaderSectionBackgroundColor() { return s_cHeaderSectionBackground; }
	static QColor s_cHeaderSectionBackground;
	static QColor GetHeaderSectionLineColor() { return s_cHeaderSectionLine; }
	static QColor s_cHeaderSectionLine;
	static QColor GetGridColor() { return s_cGrid; }
	static QColor s_cGrid;
	static QColor GetMenuBackgroundColor() { return s_cMenuBackground; }
	static QColor s_cMenuBackground;
	static QColor GetCheckMarkPossibleColor() { return s_cCheckMarkPossible; }
	static QColor s_cCheckMarkPossible;

	static QColor GetAlternateDarkBlackColor() { return s_cAlternateDarkBlack; }
	static QColor s_cAlternateDarkBlack;
	static QColor GetHighlightedTextColor() { return s_cHighlightedText; }
	static QColor s_cHighlightedText;

	static QColor GetBrightTextColor() { return s_cBrightText; }
	static QColor s_cBrightText;
	static QColor GetDisabledTextColor() { return s_cDisabledText; }
	static QColor s_cDisabledText;
	static QColor GetInactiveTextColor() { return s_cInactiveText; }
	static QColor s_cInactiveText;
};
	




#endif // QTABBEDSTYLE_H
