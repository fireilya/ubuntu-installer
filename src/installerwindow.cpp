#include "installerwindow.h"
#include "installercore.h"
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QVBoxLayout>
#include <QButtonGroup>
#include <QDebug>
#include <QProgressBar>
#include <QApplication>
#include <QDesktopWidget>
#include <QMessageBox>

namespace
{
static const double g_btnHeightCoeff = 0.08; // Доля, которую занимает высота кнопок от высоты окна
static const double g_windowSizeCoeff = 0.6; // Доля, которую занимает высота окна от высоты рабочего стола
static constexpr double g_windowRatio = 1.0 / 1.0; // Соотношения сторон окна в формате W / H
}

InstallerWindow::InstallerWindow(QWidget *parent)
    : QWidget(parent)
{
    initWindow();
    initGui();
    initInstallerCore();
    initTextLabels();
    initPackageMenu();
    initProgressBar();
    initControlButtons();
    combineWidgets();

    m_state = InstallerState::ReadInstalledPackages;
    updateView();
    m_installerCore->readInstalledPackages();
}

InstallerWindow::~InstallerWindow() {}

void InstallerWindow::initWindow()
{
    QSize desktopSize = QApplication::desktop()->size();
    int windowHeightPx = desktopSize.height() * g_windowSizeCoeff;
    window()->setFixedSize(windowHeightPx * g_windowRatio, windowHeightPx);
    window()->move(desktopSize.width() / 2 - window()->width() / 2, desktopSize.height() / 2 - window()->height() / 2);
}

void InstallerWindow::initGui()
{
    m_userText = new QLabel();
    m_backBtn = new QPushButton();
    m_forwardBtn = new QPushButton();
    m_installationStatusText = new QLabel();
    m_installationProgress = new QProgressBar();
    m_installationLogMessage = new QLabel();
    m_packageMenu = new QComboBox();
    m_installerLayout = new QVBoxLayout(this);
    m_controlButtonsLayout = new QHBoxLayout();
    m_controlButtonsGroup = new QButtonGroup();
    m_installerCore = new InstallerCore(this);
}

void InstallerWindow::initInstallerCore()
{
    connect(
        m_installerCore,
        &InstallerCore::stateChanged,
        this,
        &InstallerWindow::onCoreStateChanged);

    connect(
        m_installerCore,
        &InstallerCore::readingInstalledPackagesFinished,
        this,
        &InstallerWindow::onReadingInstalledPackagesFinished);

    connect(
        m_installerCore,
        &InstallerCore::installationProgressChanged,
        this,
        &InstallerWindow::onInstallationProgressChanged);

    connect(
        m_installerCore,
        &InstallerCore::installationLogMessageArrive,
        this,
        &InstallerWindow::onInstallationLogMessageArrive);

    connect(
        m_installerCore,
        &InstallerCore::installationFinished,
        this,
        &InstallerWindow::onInstallationFinished);

    connect(
        m_installerCore,
        &InstallerCore::errorOccur,
        this,
        &InstallerWindow::onErrorOccur);
}

void InstallerWindow::initTextLabels()
{
    QFont fontBuf = QFont();
    m_userText->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    fontBuf.setPointSize(14);
    m_userText->setFont(fontBuf);
    m_userText->setWordWrap(true);

    fontBuf.setPointSize(10);
    m_installationStatusText->setFont(fontBuf);
    m_installationStatusText->setAlignment(Qt::AlignCenter);
    m_installationStatusText->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_installationStatusText->setWordWrap(true);

    m_installationLogMessage->setFont(fontBuf);
    m_installationLogMessage->setAlignment(Qt::AlignCenter);
    m_installationLogMessage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_installationLogMessage->setWordWrap(true);
}

void InstallerWindow::initPackageMenu()
{
    QFont fontBuf = QFont();
    fontBuf.setPointSize(12);
    m_packageMenu->setFont(fontBuf);
    connect(
        m_packageMenu,
        static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
        this,
        &InstallerWindow::onPackageChosen);
}

void InstallerWindow::initProgressBar()
{
    m_installationProgress->setRange(0, 100);
    m_installationProgress->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_installationProgress->setStyleSheet(QStringLiteral(
        "QProgressBar"
        "{"
            "border: 1px solid silver;"
            "text-align: center;"
            "border-radius: 5px;"
        "}"

        "QProgressBar::chunk "
        "{"
            "background-color: SkyBlue;"
        "}"));
}

void InstallerWindow::initControlButtons()
{
    m_controlButtonsGroup->addButton(m_backBtn, BackButton);
    m_controlButtonsGroup->addButton(m_forwardBtn, ForwardButton);
    connect(m_controlButtonsGroup, &QButtonGroup::idClicked, this, &InstallerWindow::onControlButtonClicked);

    m_backBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::MinimumExpanding);
    m_backBtn->setFixedHeight(window()->height() * g_btnHeightCoeff);

    m_forwardBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::MinimumExpanding);
    m_forwardBtn->setFixedHeight(window()->height() * g_btnHeightCoeff);

    m_controlButtonsLayout->addWidget(m_backBtn);
    m_controlButtonsLayout->addStretch();
    m_controlButtonsLayout->addWidget(m_forwardBtn);
}

void InstallerWindow::combineWidgets()
{
    m_installerLayout->addWidget(m_userText);
    m_installerLayout->addWidget(m_packageMenu);
    m_installerLayout->addStretch();
    m_installerLayout->addWidget(m_installationStatusText);
    m_installerLayout->addWidget(m_installationProgress);
    m_installerLayout->addWidget(m_installationLogMessage);
    m_installerLayout->addStretch();
    m_installerLayout->addLayout(m_controlButtonsLayout);
}

void InstallerWindow::processForwardButtonClick()
{
    switch (m_state) {
    case InstallerState::Greeting:
        m_state = InstallerState::PackageChoose;
        break;
    case InstallerState::PackageChoose:
    {
        m_state = InstallerState::Installing;
        m_installerCore->installPackage(m_packageMenu->currentData().toString());
        break;
    }
    case InstallerState::JobComplete:
        QApplication::quit();
        break;
    default:
        break;
    }
    updateView();
}

void InstallerWindow::processBackButtonClick()
{
    switch (m_state) {
    case InstallerState::PackageChoose:
        m_state = InstallerState::Greeting;
        break;
    case InstallerState::JobComplete:
        m_state = InstallerState::PackageChoose;
        break;
    default:
        break;
    }
    updateView();
}

void InstallerWindow::onControlButtonClicked(int id)
{
    switch (id) {
    case BackButton:
        processBackButtonClick();
        break;
    case ForwardButton:
        processForwardButtonClick();
        break;
    default:
        break;
    }
}

void InstallerWindow::onReadingInstalledPackagesFinished()
{
    updatePackageMenu();
    m_state = InstallerState::Greeting;
    updateView();
}

void InstallerWindow::onPackageChosen(int index)
{
    if (m_state != InstallerState::PackageChoose) return;
    if (m_installerCore->packageData(m_packageMenu->currentData().toString()).isInstalled)
        m_forwardBtn->setEnabled(false);
    else m_forwardBtn->setEnabled(true);
}

void InstallerWindow::onInstallationLogMessageArrive(const QString& logMessage)
{
    m_installationLogMessage->setText(logMessage);
}

void InstallerWindow::onInstallationProgressChanged(int newProgress)
{
    m_installationProgress->setValue(newProgress);
}

void InstallerWindow::onInstallationFinished()
{
    updatePackageMenu();
    m_state = InstallerState::JobComplete;
    updateView();
}

void InstallerWindow::onErrorOccur(const QString& errorMessage)
{
    qWarning() << errorMessage << Qt::endl;
    QMessageBox msgbx;
    msgbx.setIcon(QMessageBox::Critical);
    msgbx.setStandardButtons(QMessageBox::Close);
    msgbx.setInformativeText(errorMessage);
    msgbx.exec();
    QApplication::quit();
}

void InstallerWindow::updateView()
{
    switch (m_state) {
    case InstallerState::ReadInstalledPackages:
        setReadInstalledPackagesStateView();
        break;
    case InstallerState::Greeting:
        setGreetingStateView();
        break;
    case InstallerState::PackageChoose:
        setPackageChooseStateView();
        break;
    case InstallerState::Installing:
        setInstallingStateView();
        break;
    case InstallerState::JobComplete:
        setJobCompleteView();
        break;
    default:
        break;
    }
}

void InstallerWindow::updatePackageMenu()
{
    m_packageMenu->clear();
    const auto packageList = m_installerCore->packagesList();
    for (const auto& pkg : packageList)
        m_packageMenu->addItem(QStringLiteral("%1 %2").arg(pkg, m_installerCore->packageData(pkg).isInstalled ? "(Установлено)" : ""), pkg);
}

void InstallerWindow::setReadInstalledPackagesStateView()
{
    m_userText->setText(QStringLiteral(
        "Чтение установленных пакетов..."));
    m_userText->show();
    m_packageMenu->hide();
    m_installationStatusText->hide();
    m_installationProgress->show();
    m_installationLogMessage->show();
    const auto buttons = m_controlButtonsGroup->buttons();
    for (const auto& btn : buttons)
        btn->hide();
    m_userText->setAlignment(Qt::AlignCenter);
}

void InstallerWindow::setGreetingStateView()
{
    m_userText->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_userText->setText(QStringLiteral(
        "Вас приветствует мастер установки пакетов Linux Ubuntu.\n"
        "Приложение разработал Перминов Илья Андреевич"));
    m_installationProgress->hide();
    m_backBtn->hide();
    m_forwardBtn->setText(QStringLiteral("Далее"));
    m_forwardBtn->setEnabled(true);
    m_forwardBtn->show();
    m_packageMenu->hide();
}

void InstallerWindow::setPackageChooseStateView()
{
    m_userText->setText(QStringLiteral("Выберите пакет для установки"));
    m_installerLayout->setAlignment(m_packageMenu, Qt::AlignTop);
    m_packageMenu->show();
    m_backBtn->setText(QStringLiteral("Назад"));
    m_backBtn->show();
    m_forwardBtn->setText(QStringLiteral("Установить"));
    m_forwardBtn->setEnabled(true);
    m_forwardBtn->setEnabled(!m_installerCore->packageData(m_packageMenu->currentData().toString()).isInstalled);
}

void InstallerWindow::setInstallingStateView()
{
    m_userText->setText(QStringLiteral("Установка пакета %1").arg(m_installerCore->chosenPackageName()));
    m_packageMenu->hide();
    m_installationStatusText->show();
    m_installationProgress->show();
    m_installationLogMessage->show();
    const auto buttons = m_controlButtonsGroup->buttons();
    for (const auto& btn : buttons)
        btn->hide();
}

void InstallerWindow::setJobCompleteView()
{
    m_userText->setText(QStringLiteral("Установка пакета %1 успешно завершена").arg(m_installerCore->chosenPackageName()));
    m_installationStatusText->hide();
    m_installationProgress->hide();
    m_installationLogMessage->hide();
    const auto buttons = m_controlButtonsGroup->buttons();
    for (const auto& btn : buttons)
        btn->show();
    m_backBtn->setText(QStringLiteral("К пакетам"));
    m_forwardBtn->setText(QStringLiteral("Закрыть"));
}

void InstallerWindow::onCoreStateChanged(CoreState newState)
{
    switch (newState) {
    case CoreState::InitInstallation:
        m_installationStatusText->setText(
            QStringLiteral("Initing %1 installation...").arg(m_installerCore->chosenPackageName()));
        break;
    case CoreState::GettingDependencies:
        m_installationStatusText->setText(
            QStringLiteral("Getting dependencies for %1...").arg(m_installerCore->chosenPackageName()));
        break;
    case CoreState::ReadDatabase:
        m_installationStatusText->setText(
            QStringLiteral("Reading database..."));
        break;
    case CoreState::Installing:
        m_installationStatusText->setText(
            QStringLiteral("Installing %1...").arg(m_installerCore->chosenPackageName()));
        break;
    case CoreState::SettingUp:
        m_installationStatusText->setText(
            QStringLiteral("Setting up %1...").arg(m_installerCore->chosenPackageName()));
        break;
    default:
        return;
    }
    m_installationProgress->setValue(0);
    m_installationLogMessage->setText("");
}
