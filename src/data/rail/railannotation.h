#pragma once

#include <QRectF>
#include <QFont>
#include <QBrush>
#include <QPen>
#include <QJsonObject>

enum class AnnotationType {
	Rect,
	Text
};

/**
 * 2026.11.02: Railway annotation, attached to the railway data.
 * There are two possible types:
 * (1) Rect: simply draw the rectangle. We store its position and size, using the y_coeff of station, and time (seconds from 0:00).
 * (2) Text: draw the required text on the diagram. We store its position, and font. The real size may be affected by the 
 * font size and diagram scale. Optionally, background may be added to the texts.
 */
class RailAnnotation {
	AnnotationType m_type = AnnotationType::Rect;

	// General
	double m_timepoint = 0, m_y_coeff = 0;   // position

	// For Rect
	double m_width = 0, m_height = 0;    // using the same unit as m_timepoint and m_y_coeff
	QPen m_rect_pen;
	QBrush m_rect_brush;

	// For text
	bool m_background = false;
	QString m_text;
	QFont m_text_font;
	QPen m_text_pen;
	QBrush m_text_brush;

public:
	AnnotationType type() const { return m_type; }
	void setType(AnnotationType type) { m_type = type; }

	double timepoint() const { return m_timepoint; }
	void setTimepoint(double timepoint) { m_timepoint = timepoint; }

	double y_coeff() const { return m_y_coeff; }
	void setYCoeff(double y_coeff) { m_y_coeff = y_coeff; }

	double width() const { return m_width; }
	void setWidth(double width) { m_width = width; }

	double height() const { return m_height; }
	void setHeight(double height) { m_height = height; }

	const QPen& rect_pen() const { return m_rect_pen; }
	void setRectPen(const QPen& pen) { m_rect_pen = pen; }

	const QBrush& rect_brush() const { return m_rect_brush; }
	void setRectBrush(const QBrush& brush) { m_rect_brush = brush; }

	bool background() const { return m_background; }
	void setBackground(bool background) { m_background = background; }

	const QString& text() const { return m_text; }
	void setText(const QString& text) { m_text = text; }

	const QFont& text_font() const { return m_text_font; }
	void setTextFont(const QFont& font) { m_text_font = font; }

	const QPen& text_pen() const { return m_text_pen; }
	void setTextPen(const QPen& pen) { m_text_pen = pen; }

	const QBrush& text_brush() const { return m_text_brush; }
	void setTextBrush(const QBrush& brush) { m_text_brush = brush; }

	void fromJson(const QJsonObject& obj);
	QJsonObject toJson() const;
};
