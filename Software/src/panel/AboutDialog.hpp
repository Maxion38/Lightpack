/*
 * AboutDialog.hpp
 *
 * Version, license and credits (the classic window's About tab).
 */

#pragma once

#include <QDialog>

namespace Panel
{

class AboutDialog : public QDialog
{
	Q_OBJECT
public:
	// firmware: shown when not empty (Lightpack hardware only)
	explicit AboutDialog(const QString & firmware, QWidget * parent = nullptr);
};

}
