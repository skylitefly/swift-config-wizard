// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "installpickerdialog.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "misc/directoryutils.h"
#include "misc/fileutils.h"

using namespace swift::misc;

namespace swiftcfg
{
    CInstallPickerDialog::CInstallPickerDialog(QWidget *parent) : QDialog(parent)
    {
        setWindowTitle(tr("swift Configurator"));
        setMinimumSize(560, 360);

        m_hintLabel = new QLabel(
            tr("Select the swift installation you want to configure. Only installations that have "
               "run at least once on this computer are detected automatically; use \"Browse…\" "
               "if yours is missing."),
            this);
        m_hintLabel->setWordWrap(true);

        m_listWidget = new QListWidget(this);
        connect(m_listWidget, &QListWidget::itemSelectionChanged, this, &CInstallPickerDialog::updateOkEnabled);
        connect(m_listWidget, &QListWidget::itemActivated, this, [this](QListWidgetItem *) { this->accept(); });

        auto *browseButton = new QPushButton(tr("Browse…"), this);
        connect(browseButton, &QPushButton::clicked, this, &CInstallPickerDialog::browseForDirectory);

        m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        m_buttons->addButton(browseButton, QDialogButtonBox::ActionRole);
        connect(m_buttons, &QDialogButtonBox::accepted, this, &CInstallPickerDialog::accept);
        connect(m_buttons, &QDialogButtonBox::rejected, this, &CInstallPickerDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->addWidget(m_hintLabel);
        layout->addWidget(m_listWidget, 1);
        layout->addWidget(m_buttons);

        populateList();
        updateOkEnabled();
    }

    void CInstallPickerDialog::populateList()
    {
        // Safe pre-freeze: CApplicationInfoList only touches CSwiftDirectories/CFileUtils/CApplicationInfo,
        // none of which construct a CSettingsCache/CDataCache. See the class comment in the header.
        m_installs = CApplicationInfoList::fromOtherSwiftVersionsFromDataDirectories();

        m_listWidget->clear();
        for (const CApplicationInfo &info : std::as_const(m_installs))
        {
            const QString decodedDir = CDirectoryUtils::decodeNormalizedDirectory(info.getApplicationDataDirectory());
            const bool running = isLikelyRunning(info.getApplicationDataDirectory(), info);

            QString label = decodedDir;
            if (!info.getVersionString().isEmpty()) { label += QStringLiteral(" — v%1").arg(info.getVersionString()); }
            if (running) { label += QStringLiteral("  [%1]").arg(tr("running")); }

            auto *item = new QListWidgetItem(label, m_listWidget);
            item->setData(Qt::UserRole, info.getApplicationDataDirectory());
            item->setData(Qt::UserRole + 1, running);
            if (running)
            {
                item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
                item->setToolTip(tr("This installation is currently running and cannot be configured "
                                     "until it is closed."));
            }
        }

        if (m_installs.isEmpty())
        {
            m_hintLabel->setText(tr("No existing swift installation was detected automatically. "
                                     "Use \"Browse…\" to point at one manually."));
        }
    }

    bool CInstallPickerDialog::isLikelyRunning(const QString &dataDir, const CApplicationInfo &info)
    {
        if (info.getProcessInfo().exists()) { return true; }

        const QString settingsDir = CFileUtils::appendFilePaths(dataDir, "/settings/core");
        if (!QDir(settingsDir).exists()) { return false; }

        QLockFile probe(CFileUtils::appendFilePaths(settingsDir, ".lock"));
        probe.setStaleLockTime(0);
        if (probe.tryLock(50)) {
            probe.unlock();
            return false;
        }
        return true;
    }

    void CInstallPickerDialog::browseForDirectory()
    {
        const QString dir = QFileDialog::getExistingDirectory(
            this, tr("Select swift application data directory"), QString(), QFileDialog::ShowDirsOnly);
        if (dir.isEmpty()) { return; }

        if (!QFileInfo::exists(CFileUtils::appendFilePaths(dir, "/" + CApplicationInfo::fileName())))
        {
            const auto answer = QMessageBox::warning(
                this, tr("Not a swift data directory"),
                tr("\"%1\" does not look like a swift application data directory (no appinfo.json found). "
                   "Use it anyway?")
                    .arg(dir),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer != QMessageBox::Yes) { return; }
        }

        m_selectedDataDirectory = dir;
        QDialog::accept();
    }

    void CInstallPickerDialog::updateOkEnabled()
    {
        const QListWidgetItem *item = m_listWidget->currentItem();
        const bool ok = item && (item->flags() & Qt::ItemIsEnabled);
        if (auto *okButton = m_buttons->button(QDialogButtonBox::Ok)) { okButton->setEnabled(ok); }
    }

    void CInstallPickerDialog::accept()
    {
        const QListWidgetItem *item = m_listWidget->currentItem();
        if (!item) { return; }
        m_selectedDataDirectory = item->data(Qt::UserRole).toString();
        QDialog::accept();
    }
} // namespace swiftcfg
