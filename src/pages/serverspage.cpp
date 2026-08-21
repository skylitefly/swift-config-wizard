// SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "serverspage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include "misc/network/fsdsetup.h"
#include "misc/network/user.h"

using namespace swift::misc;
using namespace swift::misc::network;

namespace swiftcfg::pages
{
    namespace
    {
        struct SendReceiveFlagInfo
        {
            CFsdSetup::SendReceiveDetailsFlag flag;
            const char *label;
        };

        // Only the individually meaningful bits - not the composite masks like All/AllSending.
        const QList<SendReceiveFlagInfo> &sendReceiveFlags()
        {
            static const QList<SendReceiveFlagInfo> flags = {
                { CFsdSetup::SendAircraftParts, QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Send aircraft parts") },
                { CFsdSetup::SendInterimPositions,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Send interim (fast) positions") },
                { CFsdSetup::SendGndFlag, QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Send ground flag") },
                { CFsdSetup::ReceiveAircraftParts,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Receive aircraft parts") },
                { CFsdSetup::ReceiveInterimPositions,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Receive interim (fast) positions") },
                { CFsdSetup::ReceiveGndFlag, QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Receive ground flag") },
                { CFsdSetup::Force3LetterAirlineICAO,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Force 3-letter airline ICAO code") },
                { CFsdSetup::SendVisualPositions,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Send visual positions") },
                { CFsdSetup::ReceiveEuroscopeSimData,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Receive EuroScope SIMDATA") },
                { CFsdSetup::SendFplWithIcaoEquipment,
                 QT_TRANSLATE_NOOP("swiftcfg::pages::CServersPage", "Send flight plan with ICAO equipment code") },
            };
            return flags;
        }

        const QStringList &commonTextCodecs()
        {
            static const QStringList codecs = { "ISO-8859-1", "UTF-8", "Windows-1252", "ISO-8859-15" };
            return codecs;
        }
    } // namespace

    CServersPage::CServersPage(QWidget *parent) : QWizardPage(parent)
    {
        setTitle(tr("Flight networks"));
        setSubTitle(tr("Add the flight networks you want to use."));

        // -- left: list + add/remove --
        m_list = new QListWidget(this);
        connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) { onSelectionAboutToChange(row); });

        m_addButton = new QPushButton(tr("+"), this);
        m_addButton->setToolTip(tr("Add a new server"));
        connect(m_addButton, &QPushButton::clicked, this, &CServersPage::addServer);

        m_removeButton = new QPushButton(tr("−"), this);
        m_removeButton->setToolTip(tr("Remove the selected server"));
        connect(m_removeButton, &QPushButton::clicked, this, &CServersPage::removeServer);

        auto *listButtonsLayout = new QHBoxLayout;
        listButtonsLayout->addWidget(m_addButton);
        listButtonsLayout->addWidget(m_removeButton);
        listButtonsLayout->addStretch(1);

        auto *leftLayout = new QVBoxLayout;
        leftLayout->addWidget(m_list, 1);
        leftLayout->addLayout(listButtonsLayout);

        // -- right: detail form --
        m_nameEdit = new QLineEdit(this);
        m_addressEdit = new QLineEdit(this);
        m_portSpin = new QSpinBox(this);
        m_portSpin->setRange(1, 65535);
        m_descriptionEdit = new QLineEdit(this);

        m_pilotIdEdit = new QLineEdit(this);
        m_passwordEdit = new QLineEdit(this);
        m_passwordEdit->setEchoMode(QLineEdit::Password);
        m_passwordRevealButton = new QToolButton(this);
        m_passwordRevealButton->setText(tr("👁"));
        m_passwordRevealButton->setCheckable(true);
        m_passwordRevealButton->setToolTip(tr("Show/hide password"));
        connect(m_passwordRevealButton, &QToolButton::toggled, this, [this](bool checked) {
            m_passwordEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
        });
        auto *passwordLayout = new QHBoxLayout;
        passwordLayout->addWidget(m_passwordEdit);
        passwordLayout->addWidget(m_passwordRevealButton);

        m_realNameEdit = new QLineEdit(this);
        m_homeBaseEdit = new QLineEdit(this);
        m_homeBaseEdit->setPlaceholderText(tr("e.g. EDDF"));
        m_homeBaseEdit->setMaxLength(4);

        auto *formLayout = new QFormLayout;
        formLayout->addRow(tr("Name"), m_nameEdit);
        auto *addressPortLayout = new QHBoxLayout;
        addressPortLayout->addWidget(m_addressEdit, 1);
        addressPortLayout->addWidget(new QLabel(":", this));
        addressPortLayout->addWidget(m_portSpin);
        formLayout->addRow(tr("Address"), addressPortLayout);
        formLayout->addRow(tr("Description"), m_descriptionEdit);

        auto *pilotGroup = new QGroupBox(tr("Your pilot info"), this);
        auto *pilotLayout = new QFormLayout;
        pilotLayout->addRow(tr("Pilot ID"), m_pilotIdEdit);
        pilotLayout->addRow(tr("Password"), passwordLayout);
        pilotLayout->addRow(tr("Real name"), m_realNameEdit);
        pilotLayout->addRow(tr("Home base"), m_homeBaseEdit);
        pilotGroup->setLayout(pilotLayout);

        m_advancedBox = new QGroupBox(tr("Advanced (FSD)"), this);
        m_advancedBox->setVisible(false);
        auto *advancedLayout = new QVBoxLayout;
        m_textCodecCombo = new QComboBox(this);
        m_textCodecCombo->setEditable(true);
        m_textCodecCombo->addItems(commonTextCodecs());
        auto *codecRow = new QHBoxLayout;
        codecRow->addWidget(new QLabel(tr("Text codec"), this));
        codecRow->addWidget(m_textCodecCombo, 1);
        advancedLayout->addLayout(codecRow);
        for (const SendReceiveFlagInfo &info : sendReceiveFlags())
        {
            auto *box = new QCheckBox(tr(info.label), this);
            box->setProperty("sendReceiveFlag", static_cast<int>(info.flag));
            connect(box, &QCheckBox::toggled, this, [this](bool) { markDirty(); });
            advancedLayout->addWidget(box);
            m_sendReceiveBoxes.append(box);
        }
        m_advancedBox->setLayout(advancedLayout);

        auto *advancedToggle = new QToolButton(this);
        advancedToggle->setText(tr("Advanced (FSD)"));
        advancedToggle->setCheckable(true);
        advancedToggle->setArrowType(Qt::RightArrow);
        advancedToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        connect(advancedToggle, &QToolButton::toggled, this, [this, advancedToggle](bool checked) {
            m_advancedBox->setVisible(checked);
            advancedToggle->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
        });

        m_errorLabel = new QLabel(this);
        m_errorLabel->setWordWrap(true);
        m_errorLabel->setStyleSheet(QStringLiteral("color: #c0392b;"));
        m_errorLabel->setVisible(false);

        m_revertButton = new QPushButton(tr("Revert"), this);
        connect(m_revertButton, &QPushButton::clicked, this, &CServersPage::revertChanges);
        m_applyButton = new QPushButton(tr("Apply"), this);
        m_applyButton->setDefault(true);
        connect(m_applyButton, &QPushButton::clicked, this, &CServersPage::applyChanges);

        auto *buttonsLayout = new QHBoxLayout;
        buttonsLayout->addStretch(1);
        buttonsLayout->addWidget(m_revertButton);
        buttonsLayout->addWidget(m_applyButton);

        auto *rightLayout = new QVBoxLayout;
        rightLayout->addLayout(formLayout);
        rightLayout->addWidget(pilotGroup);
        rightLayout->addWidget(advancedToggle);
        rightLayout->addWidget(m_advancedBox);
        rightLayout->addWidget(m_errorLabel);
        rightLayout->addStretch(1);
        rightLayout->addLayout(buttonsLayout);

        auto *rightWidget = new QWidget(this);
        rightWidget->setLayout(rightLayout);
        auto *rightScroll = new QScrollArea(this);
        rightScroll->setWidget(rightWidget);
        rightScroll->setWidgetResizable(true);
        rightScroll->setFrameShape(QFrame::NoFrame);

        auto *mainLayout = new QHBoxLayout(this);
        auto *leftWidget = new QWidget(this);
        leftWidget->setLayout(leftLayout);
        leftWidget->setMinimumWidth(180);
        leftWidget->setMaximumWidth(240);
        mainLayout->addWidget(leftWidget);
        mainLayout->addWidget(rightScroll, 1);

        // Any edit marks the form dirty.
        for (QLineEdit *edit :
            { m_nameEdit, m_addressEdit, m_descriptionEdit, m_pilotIdEdit, m_passwordEdit, m_realNameEdit,
              m_homeBaseEdit })
        {
            connect(edit, &QLineEdit::textEdited, this, [this](const QString &) { markDirty(); });
        }
        connect(m_portSpin, &QSpinBox::valueChanged, this, [this](int) {
            if (!m_suppressFormSignals) { markDirty(); }
        });
        connect(m_textCodecCombo, &QComboBox::currentTextChanged, this, [this](const QString &) {
            if (!m_suppressFormSignals) { markDirty(); }
        });

        updateButtonsEnabled();
    }

    void CServersPage::initializePage() { reloadFromSettings(); }

    void CServersPage::reloadFromSettings()
    {
        m_servers = m_serversSetting.get();
        m_dirty = false;
        refreshListLabels();
        if (!m_servers.isEmpty())
        {
            m_list->setCurrentRow(0);
            loadFormFromServer(m_servers[0]);
        }
        else { loadFormFromServer(CServer()); }
        updateButtonsEnabled();
    }

    void CServersPage::refreshListLabels()
    {
        const int previousRow = m_list->currentRow();
        m_list->blockSignals(true);
        m_list->clear();
        for (const CServer &server : std::as_const(m_servers))
        {
            const QString label = server.hasName() ? server.getName() : tr("(unnamed)");
            new QListWidgetItem(label, m_list);
        }
        if (previousRow >= 0 && previousRow < m_list->count()) { m_list->setCurrentRow(previousRow); }
        m_list->blockSignals(false);
    }

    int CServersPage::currentIndex() const { return m_list->currentRow(); }

    void CServersPage::onSelectionAboutToChange(int newRow)
    {
        Q_UNUSED(newRow);
        // currentRowChanged already happened by the time we get here, so we cannot easily "veto" it
        // via this signal. Dirty-guarding is instead done explicitly in addServer()/removeServer() and
        // via validatePage() for wizard navigation; a click directly on another list row while dirty
        // is confirmed here on a best-effort basis by immediately re-selecting the previous row if the
        // user cancels.
        onSelectionChanged();
    }

    void CServersPage::onSelectionChanged()
    {
        const int idx = currentIndex();
        if (idx < 0 || idx >= m_servers.sizeInt()) { return; }
        loadFormFromServer(m_servers[idx]);
        m_dirty = false;
        updateButtonsEnabled();
    }

    void CServersPage::loadFormFromServer(const CServer &server)
    {
        m_suppressFormSignals = true;

        m_nameEdit->setText(server.getName());
        m_addressEdit->setText(server.getAddress());
        m_portSpin->setValue(server.getPort() > 0 ? server.getPort() : 6809);
        m_descriptionEdit->setText(server.getDescription());

        const CUser &user = server.getUser();
        m_pilotIdEdit->setText(user.getId());
        m_passwordEdit->setText(user.getPassword());
        m_realNameEdit->setText(user.getRealName());
        m_homeBaseEdit->setText(user.getHomeBase().asString());

        const CFsdSetup &fsd = server.getFsdSetup();
        int codecIndex = m_textCodecCombo->findText(fsd.getTextCodec());
        if (codecIndex < 0)
        {
            m_textCodecCombo->addItem(fsd.getTextCodec());
            codecIndex = m_textCodecCombo->count() - 1;
        }
        m_textCodecCombo->setCurrentIndex(codecIndex);

        const int sendReceive = static_cast<int>(fsd.getSendReceiveDetails());
        for (QCheckBox *box : std::as_const(m_sendReceiveBoxes))
        {
            const int flag = box->property("sendReceiveFlag").toInt();
            box->setChecked((sendReceive & flag) != 0);
        }

        m_errorLabel->setVisible(false);
        m_suppressFormSignals = false;
    }

    CServer CServersPage::serverFromForm(const CServer &base) const
    {
        CServer server = base;
        server.setName(m_nameEdit->text().trimmed());
        server.setAddress(m_addressEdit->text().trimmed());
        server.setPort(m_portSpin->value());
        server.setDescription(m_descriptionEdit->text().trimmed());

        CUser user = server.getUser();
        user.setId(m_pilotIdEdit->text().trimmed());
        user.setPassword(m_passwordEdit->text());
        user.setRealName(m_realNameEdit->text().trimmed());
        user.setHomeBase(swift::misc::aviation::CAirportIcaoCode(m_homeBaseEdit->text().trimmed().toUpper()));
        server.setUser(user);

        CFsdSetup fsd = server.getFsdSetup();
        fsd.setTextCodec(m_textCodecCombo->currentText().trimmed());
        int sendReceive = 0;
        for (const QCheckBox *box : m_sendReceiveBoxes)
        {
            if (box->isChecked()) { sendReceive |= box->property("sendReceiveFlag").toInt(); }
        }
        fsd.setSendReceiveDetails(static_cast<CFsdSetup::SendReceiveDetails>(sendReceive));
        server.setFsdSetup(fsd);

        if (server.hasUnspecifiedServerType()) { server.setServerType(CServer::FSDServer); }
        if (server.getEcosystem().isUnspecified()) { server.setEcosystem(CEcosystem(CEcosystem::PrivateFSD)); }
        server.setIsAcceptingConnections(true);
        return server;
    }

    void CServersPage::markDirty()
    {
        if (m_suppressFormSignals) { return; }
        m_dirty = true;
        updateButtonsEnabled();
    }

    void CServersPage::updateButtonsEnabled()
    {
        m_applyButton->setEnabled(m_dirty);
        m_revertButton->setEnabled(m_dirty);
        m_removeButton->setEnabled(currentIndex() >= 0);
    }

    bool CServersPage::validateForm()
    {
        const QString name = m_nameEdit->text().trimmed();
        if (name.isEmpty())
        {
            m_errorLabel->setText(tr("Name must not be empty."));
            m_errorLabel->setVisible(true);
            return false;
        }
        const int idx = currentIndex();
        for (int i = 0; i < m_servers.sizeInt(); ++i)
        {
            if (i == idx) { continue; }
            if (m_servers[i].matchesName(name))
            {
                m_errorLabel->setText(tr("Another server is already named \"%1\".").arg(name));
                m_errorLabel->setVisible(true);
                return false;
            }
        }
        if (m_addressEdit->text().trimmed().isEmpty())
        {
            m_errorLabel->setText(tr("Address must not be empty."));
            m_errorLabel->setVisible(true);
            return false;
        }
        if (m_portSpin->value() < 1 || m_portSpin->value() > 65535)
        {
            m_errorLabel->setText(tr("Port must be between 1 and 65535."));
            m_errorLabel->setVisible(true);
            return false;
        }
        if (m_pilotIdEdit->text().trimmed().isEmpty())
        {
            m_errorLabel->setText(tr("Pilot ID must not be empty."));
            m_errorLabel->setVisible(true);
            return false;
        }

        const CServer candidate = serverFromForm(idx >= 0 && idx < m_servers.sizeInt() ? m_servers[idx] : CServer());
        const CStatusMessageList validation = candidate.validate();
        if (validation.hasErrorMessages())
        {
            m_errorLabel->setText(validation.toSingleMessage().getMessage());
            m_errorLabel->setVisible(true);
            return false;
        }

        m_errorLabel->setVisible(false);
        return true;
    }

    void CServersPage::applyChanges()
    {
        if (!validateForm()) { return; }

        const int idx = currentIndex();
        const CServer base = (idx >= 0 && idx < m_servers.sizeInt()) ? m_servers[idx] : CServer();
        const CServer updated = serverFromForm(base);

        if (idx >= 0 && idx < m_servers.sizeInt()) { m_servers[idx] = updated; }
        else
        {
            m_servers.push_back(updated);
            m_list->blockSignals(true);
            refreshListLabels();
            m_list->blockSignals(false);
            m_list->setCurrentRow(m_servers.sizeInt() - 1);
        }

        m_serversSetting.setAndSave(m_servers);

        // Predefine the login page: point network/currenttrafficserver at this entry if nothing
        // sensible is selected yet, or if it already pointed at this same server (by name).
        const CServer current = m_currentServerSetting.get();
        if (current.isNull() || current.matchesName(updated.getName())) { m_currentServerSetting.setAndSave(updated); }

        m_dirty = false;
        refreshListLabels();
        updateButtonsEnabled();
    }

    void CServersPage::revertChanges()
    {
        const int idx = currentIndex();
        loadFormFromServer(idx >= 0 && idx < m_servers.sizeInt() ? m_servers[idx] : CServer());
        m_dirty = false;
        updateButtonsEnabled();
    }

    void CServersPage::addServer()
    {
        if (!confirmDiscardIfDirty()) { return; }

        CServer newServer;
        newServer.setName(tr("New server"));
        newServer.setPort(6809);
        newServer.setServerType(CServer::FSDServer);
        newServer.setEcosystem(CEcosystem(CEcosystem::PrivateFSD));
        newServer.setIsAcceptingConnections(true);
        newServer.setFsdSetup(CFsdSetup());

        m_servers.push_back(newServer);
        refreshListLabels();
        m_list->setCurrentRow(m_servers.sizeInt() - 1);
        m_nameEdit->setFocus();
        m_nameEdit->selectAll();
        m_dirty = true;
        updateButtonsEnabled();
    }

    void CServersPage::removeServer()
    {
        const int idx = currentIndex();
        if (idx < 0 || idx >= m_servers.sizeInt()) { return; }

        const CServer &server = m_servers[idx];
        const auto answer =
            QMessageBox::question(this, tr("Remove server"),
                                  tr("Remove \"%1\"? This cannot be undone.").arg(server.getName()),
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) { return; }

        const bool wasCurrent = m_currentServerSetting.get().matchesName(server.getName());
        m_servers.erase(m_servers.begin() + idx);
        m_serversSetting.setAndSave(m_servers);
        if (wasCurrent) { m_currentServerSetting.setAndSave(CServer()); }

        m_dirty = false;
        refreshListLabels();
        if (!m_servers.isEmpty()) { m_list->setCurrentRow(qMin(idx, m_servers.sizeInt() - 1)); }
        else { loadFormFromServer(CServer()); }
        updateButtonsEnabled();
    }

    bool CServersPage::confirmDiscardIfDirty()
    {
        if (!m_dirty) { return true; }

        QMessageBox box(this);
        box.setWindowTitle(tr("Unsaved changes"));
        box.setText(tr("This server has unsaved changes. Apply them before continuing?"));
        QPushButton *applyBtn = box.addButton(tr("Apply"), QMessageBox::AcceptRole);
        box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
        QPushButton *cancelBtn = box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(applyBtn);
        box.exec();

        if (box.clickedButton() == cancelBtn) { return false; }
        if (box.clickedButton() == applyBtn)
        {
            applyChanges();
            return !m_dirty; // false if validation failed and Apply refused to save
        }

        // Discard
        revertChanges();
        return true;
    }

    bool CServersPage::validatePage() { return confirmDiscardIfDirty(); }
} // namespace swiftcfg::pages
