/*
 * ProfileNameDialog.hpp
 *
 * Asks for the name of a new profile.
 */

#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;

namespace Panel
{

class ProfileNameDialog : public QDialog
{
	Q_OBJECT
public:
	explicit ProfileNameDialog(QWidget * parent = nullptr);
	QString name() const;
private:
	void validate();
	QLineEdit * m_name;
	QLabel * m_problem;
	QPushButton * m_save;
};

}
