/*
 * ProfileNameDialog.cpp
 */

#include "ProfileNameDialog.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "PanelTheme.hpp"
#include "Settings.hpp"

using namespace SettingsScope;

namespace Panel
{

ProfileNameDialog::ProfileNameDialog(QWidget * parent)
	: QDialog(parent)
{
	setWindowTitle(tr("New profile"));
	setWindowFlag(Qt::WindowStaysOnTopHint);
	setWindowFlag(Qt::WindowContextHelpButtonHint, false);
	setStyleSheet(PanelTheme::themed(QStringLiteral(
		"QWidget { background: #262626; color: #e4e4e4; font-family: 'Segoe UI'; font-size: 10pt; }"
		"QLineEdit { background: #1f1f1f; border: 1px solid #444444; border-radius: 6px; padding: 5px 8px; }"
		"QLabel#problem { color: #f0a37a; font-size: 9pt; }"
		"QPushButton { background: #333333; border: 1px solid #444444; border-radius: 6px; padding: 5px 16px; }"
		"QPushButton:hover { background: #3c3c3c; }"
		"QPushButton:disabled { color: #5c5c5c; border-color: #333333; }")));

	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(20, 18, 20, 16);
	layout->setSpacing(10);
	layout->addWidget(new QLabel(tr("Name of the new profile"), this));
	m_name = new QLineEdit(this);
	m_name->setMinimumWidth(280);
	layout->addWidget(m_name);
	m_problem = new QLabel(this);
	m_problem->setObjectName(QStringLiteral("problem"));
	layout->addWidget(m_problem);

	auto * buttons = new QHBoxLayout();
	buttons->addStretch(1);
	auto * cancel = new QPushButton(tr("Cancel"), this);
	cancel->setAutoDefault(false);
	m_save = new QPushButton(tr("Save"), this);
	m_save->setDefault(true);
	buttons->addWidget(cancel);
	buttons->addWidget(m_save);
	layout->addLayout(buttons);

	connect(m_name, &QLineEdit::textChanged, this, &ProfileNameDialog::validate);
	connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
	connect(m_save, &QPushButton::clicked, this, &QDialog::accept);

	// Suggest a free name
	const QStringList existing = Settings::findAllProfiles();
	const QString base = tr("New profile");
	QString suggestion = base;
	for (int i = 2; existing.contains(suggestion, Qt::CaseInsensitive); ++i)
		suggestion = QStringLiteral("%1 %2").arg(base).arg(i);
	m_name->setText(suggestion);
	m_name->selectAll();
}

QString ProfileNameDialog::name() const
{
	return m_name->text().trimmed();
}

void ProfileNameDialog::validate()
{
	QString problem;
	if (Settings::findAllProfiles().contains(name(), Qt::CaseInsensitive))
		problem = tr("A profile already has this name.");
	else if (!name().isEmpty() && !Settings::isValidProfileName(name()))
		problem = tr("This name cannot be used for a file.");
	m_problem->setText(problem);
	m_save->setEnabled(problem.isEmpty() && !name().isEmpty());
}

}
