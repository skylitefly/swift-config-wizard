// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SWIFTCFG_CONFIGWIZARD_H
#define SWIFTCFG_CONFIGWIZARD_H

#include <QScopedPointer>
#include <QWizard>

#include "core/application/applicationsettings.h"
#include "misc/settingscache.h"

namespace Ui
{
    class CConfigWizard;
}
namespace swiftcfg
{
    //! The swiftconfig wizard shell, ported from neoswift's CConfigurationWizard
    //! (third_party/pilotclient's fork sibling), adapted to:
    //!  - a Servers page built on upstream CServer/CServerList instead of the fork's
    //!    private FSD-autodiscovery model (see serverspage.h)
    //!  - de-branded strings (no "NeoSwift")
    //!
    //! Pages still marked TODO below are currently placeholders reusing the closest
    //! available upstream component unmodified; porting the fork's specific UX
    //! improvements for those is tracked separately (see project plan step 6).
    class CConfigWizard : public QWizard
    {
        Q_OBJECT

    public:
        //! Page ids
        enum Pages
        {
            Welcome,
            DataLoad, //!< not part of the visible flow, loaded silently in background
            CopyModels,
            CopySettingsAndCaches,
            Servers,
            SelectSimulator, //!< checkboxes only
            SetupSimulators, //!< per-simulator tab config
            FirstModelSet,
            XSwiftBus,
            ConfigHotkeys
        };

        //! Constructor
        explicit CConfigWizard(QWidget *parent = nullptr);

        //! Destructor
        ~CConfigWizard() override;

        //! \copydoc QWizard::nextId
        int nextId() const override;

    private:
        void wizardCurrentIdChanged(int id);
        void ended();
        void setParentOpacity(qreal opacity);
        void setScreenGeometry();

        QScopedPointer<Ui::CConfigWizard> ui;
        swift::misc::CSetting<swift::core::application::TEnabledSimulators> m_enabledSimulators { this };
    };
} // namespace swiftcfg

#endif // SWIFTCFG_CONFIGWIZARD_H
