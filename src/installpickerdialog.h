// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SWIFTCFG_INSTALLPICKERDIALOG_H
#define SWIFTCFG_INSTALLPICKERDIALOG_H

#include <QDialog>
#include <QString>

#include "misc/applicationinfo.h"
#include "misc/applicationinfolist.h"

class QListWidget;
class QLabel;
class QDialogButtonBox;

namespace swiftcfg
{
    //! Stage 1 dialog: pick which existing swift installation to configure.
    //!
    //! Deliberately runs before swift::misc::setMockCacheRootDirectory() is called, so it must only ever
    //! touch swift types that are provably safe pre-freeze: plain value objects (CApplicationInfo,
    //! CApplicationInfoList, CProcessInfo) and stateless path helpers (CSwiftDirectories, CFileUtils,
    //! CDirectoryUtils). None of those construct a CSettingsCache/CDataCache or otherwise call
    //! CValueCache::getCacheRootDirectory(), which is the call that freezes the cache root. See
    //! src/misc/valuecache.cpp for the freeze guard this all has to stay clear of.
    class CInstallPickerDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit CInstallPickerDialog(QWidget *parent = nullptr);

        //! Application data directory of the selected installation
        //! (this is exactly the string to pass to swift::misc::setMockCacheRootDirectory)
        const QString &selectedDataDirectory() const { return m_selectedDataDirectory; }

        //! Best-effort check whether a swift instance from dataDir is currently running.
        //! Cross-checks the last known process recorded in <dataDir>/appinfo.json against the OS,
        //! and additionally probes <dataDir>/settings/core/.lock the same way swift's own
        //! CSettingsCache does before committing settings (see settingscache.cpp).
        //! Public: main.cpp re-runs this as the authoritative gate right before redirecting the cache
        //! root, since the dialog's own use of it (disabling running entries) is only a UX nicety and
        //! is bypassed entirely by "Browse..." and by --datadir.
        static bool isLikelyRunning(const QString &dataDir, const swift::misc::CApplicationInfo &info);

    private:
        void populateList();
        void browseForDirectory();
        void updateOkEnabled();
        void accept() override;

        swift::misc::CApplicationInfoList m_installs;
        QListWidget *m_listWidget = nullptr;
        QLabel *m_hintLabel = nullptr;
        QDialogButtonBox *m_buttons = nullptr;
        QString m_selectedDataDirectory;
    };
} // namespace swiftcfg

#endif // SWIFTCFG_INSTALLPICKERDIALOG_H
