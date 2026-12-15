/*
 * AboutDialog.cpp
 */

#include "AboutDialog.hpp"

#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "PanelTheme.hpp"
#include "version.h"

namespace Panel
{

namespace
{
	QString link(const char * url, const QString & text)
	{
		return PanelTheme::themed(QStringLiteral("<a href=\"%1\" style=\"color:#8ab4f8;\">%2</a>")).arg(QLatin1String(url), text);
	}

	QLabel * makeText(const QString & html, QWidget * parent)
	{
		auto * label = new QLabel(html, parent);
		label->setTextFormat(Qt::RichText);
		label->setWordWrap(true);
		label->setOpenExternalLinks(true);
		return label;
	}
}

AboutDialog::AboutDialog(const QString & firmware, QWidget * parent)
	: QDialog(parent)
{
	setWindowTitle(tr("About Prismatik"));
	setWindowFlag(Qt::WindowStaysOnTopHint);
	setWindowFlag(Qt::WindowContextHelpButtonHint, false);
	setStyleSheet(PanelTheme::styleSheet() + PanelTheme::themed(QStringLiteral( // for the scroll bar
		"QWidget { background: #1f1f1f; color: #e4e4e4; font-family: 'Segoe UI'; font-size: 10pt; }"
		"QLabel#aboutTitle { font-size: 15pt; }"
		"QLabel#aboutSmall { color: #a8a8a8; font-size: 9pt; }"
		"QTextBrowser { background: #262626; border: 1px solid #383838; border-radius: 8px; padding: 6px 10px; }"
		"QPushButton { background: #333333; border: 1px solid #444444; border-radius: 6px; padding: 5px 16px; }"
		"QPushButton:hover { background: #3c3c3c; }")));

	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(24, 20, 24, 18);
	layout->setSpacing(10);

	auto * title = new QLabel(tr("Prismatik (unofficial fork)"), this);
	title->setObjectName(QStringLiteral("aboutTitle"));
	layout->addWidget(title);

	QString version = tr("Version %1").arg(QStringLiteral(VERSION_STR));
#ifdef GIT_REVISION
	version += QStringLiteral(" (") + QStringLiteral(GIT_REVISION) + QStringLiteral(")");
#endif
	version += QStringLiteral(" · Qt ") + QLatin1String(QT_VERSION_STR);
	if (!firmware.isEmpty())
		version += QStringLiteral(" · ") + tr("firmware %1").arg(firmware);
	auto * versionLabel = new QLabel(version, this);
	versionLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
	layout->addWidget(versionLabel);

	// Same terms as the classic About tab
	QString license = tr("This program is distributed \"as is\". Its source code is under the %1. "
		"No warranty of any kind is expressed or implied. The authors will not be liable for data loss, damages, "
		"loss of profits or any other kind of loss while using or misusing this software. All content, such as icons, "
		"plugins, bitmaps etc. is under %2 unless noted otherwise.")
		.arg(link("https://www.gnu.org/licenses/gpl-3.0.html", tr("GPL v3 license")),
			 link("https://creativecommons.org/licenses/by-sa/3.0/", QStringLiteral("CC-BY-SA")));
	license += QStringLiteral("<br><br>");
	license += tr("Built with the %1 framework, the %2 and the %3 icon set by P.J. Onori.")
		.arg(link("https://www.qt.io/", QStringLiteral("Qt")),
			 link("https://www.openssl.org/", QStringLiteral("OpenSSL Toolkit")),
			 link("http://somerandomdude.com/work/iconic/", QStringLiteral("Iconic")));
#if defined(SOUNDVIZ_SUPPORT) && defined(BASS_SOUND_SUPPORT)
	license += QLatin1Char(' ') + tr("The sound visualizer uses the %1 library.")
		.arg(link("https://www.un4seen.com/", QStringLiteral("BASS")));
#endif
	auto * licenseLabel = makeText(license, this);
	licenseLabel->setObjectName(QStringLiteral("aboutSmall"));
	layout->addWidget(licenseLabel);

	layout->addSpacing(4);
	layout->addWidget(new QLabel(tr("Credits"), this));
	auto * credits = new QTextBrowser(this);
	credits->setOpenExternalLinks(true);
	QFile cast(QStringLiteral(":/text/cast.html"));
	if (cast.open(QIODevice::ReadOnly))
		credits->setHtml(QString::fromUtf8(cast.readAll()));
	layout->addWidget(credits, 1);

	auto * buttons = new QHBoxLayout();
	buttons->addStretch(1);
	auto * close = new QPushButton(tr("Close"), this);
	close->setDefault(true);
	buttons->addWidget(close);
	layout->addLayout(buttons);
	connect(close, &QPushButton::clicked, this, &QDialog::accept);

	resize(500, 600);
}

}
