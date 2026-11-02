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
	AnnotationType m_type;

	// General
	double m_timepoint, m_y_coeff;   // position

	// For Rect
	double m_width, m_height;    // using the same unit as m_timepoint and m_y_coeff
	QPen m_rect_pen;
	QBrush m_rect_brush;

	// For text
	bool m_background;
	QString m_text;
	QFont m_text_font;
	QPen m_text_pen;
	QBrush m_text_brush;

public:
	void fromJson(const QJsonObject& obj);
	QJsonObject toJson() const;
};
