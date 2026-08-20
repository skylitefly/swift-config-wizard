// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QApplication>
#include <QCommandLineOption>
#include <QLocale>
#include <QMessageBox>
#include <QString>
#include <QTranslator>
#include <QVersionNumber>

#include "config/buildconfig.h"
#include "core/db/databasereaderconfig.h"
#include "core/webdataservices.h"
#include "gui/guiapplication.h"
#include "misc/applicationinfo.h"
#include "misc/fileutils.h"
#include "misc/icons.h"
#include "misc/valuecache.h"

#include "configwizard.h"
#include "installpickerdialog.h"

using namespace swift::config;
using namespace swift::core;
using namespace swift::core::db;
using namespace swift::gui;
using namespace swift::misc;

namespace
{
    //! Manual argv scan for --datadir, done before any swift type that could freeze the cache root is
    //! touched. Deliberately NOT a QCommandLineParser: that class calls process()/exit() on unknown
    //! options, and at this point CApplication hasn't registered its own option set yet (that only
    //! happens once we're safely past setMockCacheRootDirectory, in stage 2 below).
    QString extractArgument(const QStringList &args, const QString &name)
    {
        const QString dashDash = QStringLiteral("--") + name;
        const QString dashDashEquals = dashDash + QStringLiteral("=");
        for (int i = 0; i < args.size(); ++i)
        {
            const QString &a = args.at(i);
            if (a == dashDash && i + 1 < args.size()) { return args.at(i + 1); }
            if (a.startsWith(dashDashEquals)) { return a.mid(dashDashEquals.size()); }
        }
        return {};
    }

    //! Reads <dataDir>/appinfo.json if present. Safe pre-freeze: see CInstallPickerDialog's class comment.
    CApplicationInfo readAppInfo(const QString &dataDir)
    {
        const QString appInfoFile = CFileUtils::appendFilePaths(dataDir, "/" + CApplicationInfo::fileName());
        const QString json = CFileUtils::readFileToString(appInfoFile);
        return json.isEmpty() ? CApplicationInfo() : CApplicationInfo::fromJson(json);
    }

    //! Major/minor must match the pinned pilotclient version this binary was built against; a patch/
    //! revision mismatch is only a warning. See risk #2 in the project plan: we link a pinned upstream
    //! version, but the user's installation can be any version.
    bool checkVersionCompatible(const CApplicationInfo &info)
    {
        if (info.getVersionString().isEmpty())
        {
            // Fresh install that never ran, or a manually browsed directory - nothing to check against.
            return true;
        }

        const QVersionNumber targetVersion = QVersionNumber::fromString(info.getVersionString());
        const QVersionNumber ourVersion(CBuildConfig::versionMajor(), CBuildConfig::versionMinor(),
                                        CBuildConfig::versionRevision());
        if (targetVersion.isNull()) { return true; }

        if (targetVersion.majorVersion() != ourVersion.majorVersion() ||
            targetVersion.minorVersion() != ourVersion.minorVersion())
        {
            QMessageBox::critical(
                nullptr, QObject::tr("Version mismatch"),
                QObject::tr("This swiftconfig was built against swift %1, but the selected installation is "
                             "swift %2. Configuring it could corrupt its settings. Please use a swiftconfig "
                             "build that matches your swift version.")
                    .arg(ourVersion.toString(), targetVersion.toString()));
            return false;
        }

        if (targetVersion != ourVersion)
        {
            QMessageBox::warning(
                nullptr, QObject::tr("Version difference"),
                QObject::tr("This swiftconfig was built against swift %1, the selected installation is swift "
                             "%2. This should still work, but if something looks wrong, get a matching build.")
                    .arg(ourVersion.toString(), targetVersion.toString()));
        }
        return true;
    }

    //! Loads translations/swiftconfig_<locale>.qm from next to the executable. Upstream's CGuiApplication
    //! does no translator loading of its own (that's a fork-only addition we can't inherit since we link
    //! plain upstream) - so we do exactly what the fork's guiapplication.cpp does, just from our own
    //! main() instead of a patched CGuiApplication constructor.
    void loadTranslator(const QString &forcedLocale)
    {
        auto *translator = new QTranslator(qApp);
        const QString locale = forcedLocale.isEmpty() ? QLocale::system().name() : forcedLocale;
        if (translator->load(QStringLiteral("swiftconfig_") + locale,
                             QCoreApplication::applicationDirPath() + "/translations"))
        {
            QCoreApplication::installTranslator(translator);
        }
    }
} // namespace

int main(int argc, char *argv[])
{
    QApplication qa(argc, argv);
    Q_UNUSED(qa)

    // Load translations before anything is shown, including the stage-1 install picker below - not
    // just the wizard - so both use the system locale (or --uilang) consistently. This is a plain
    // QCoreApplication::installTranslator() call, unrelated to the cache-root freeze guard, so unlike
    // --datadir it's fine to already resolve --uilang here via the same manual scan.
    loadTranslator(extractArgument(QCoreApplication::arguments(), QStringLiteral("uilang")));

    // ------------------------------------------------------------------
    // Stage 1: pick which swift installation to configure, and redirect
    // the cache root to it. Nothing here may construct a CSettingsCache,
    // CDataCache, or anything that transitively does - that would call
    // CValueCache::getCacheRootDirectory() and permanently freeze the
    // root before we get a chance to override it. See CInstallPickerDialog's
    // class comment for exactly which swift types are safe to use here.
    // ------------------------------------------------------------------
    QString dataDir = extractArgument(QCoreApplication::arguments(), QStringLiteral("datadir"));

    if (dataDir.isEmpty())
    {
        swiftcfg::CInstallPickerDialog picker;
        if (picker.exec() != QDialog::Accepted) { return EXIT_FAILURE; }
        dataDir = picker.selectedDataDirectory();
    }

    if (dataDir.isEmpty()) { return EXIT_FAILURE; }

    const CApplicationInfo targetInfo = readAppInfo(dataDir);
    if (!checkVersionCompatible(targetInfo)) { return EXIT_FAILURE; }

    if (swiftcfg::CInstallPickerDialog::isLikelyRunning(dataDir, targetInfo))
    {
        QMessageBox::warning(nullptr, QObject::tr("swift is running"),
                              QObject::tr("The selected swift installation appears to be running right now. "
                                           "Please close it first - swiftconfig's changes would otherwise be "
                                           "overwritten when it exits."));
        return EXIT_FAILURE;
    }

    // The one line all of this exists for: everything constructed from here on - settings, data cache,
    // model sets, DB cache - transparently targets the chosen installation instead of our own.
    setMockCacheRootDirectory(dataDir);

    // ------------------------------------------------------------------
    // Stage 2: business as usual, mirrors swiftlauncher/main.cpp.
    // ------------------------------------------------------------------
    CGuiApplication a(QStringLiteral("swiftconfig"), CApplicationInfo::Launcher, CIcons::swiftLauncher1024());
    const QCommandLineOption uilangOption(
        "uilang", QCoreApplication::translate("main", "Force a UI language, e.g. zh_CN or en."), "locale");
    a.addParserOption(uilangOption); // registers it for --help; already applied by loadTranslator() above
    if (!a.parseCommandLineArgsAndLoadSetup()) { return EXIT_FAILURE; }
    a.initAndStartWebDataServices(CWebReaderFlags::AllSwiftDbReaders, CDatabaseReaderConfigList::forLauncher());
    a.startCoreFacadeWithoutContexts();
    if (!a.start())
    {
        a.gracefulShutdown();
        return EXIT_FAILURE;
    }

    swiftcfg::CConfigWizard wizard;
    wizard.show();
    return a.exec();
}
