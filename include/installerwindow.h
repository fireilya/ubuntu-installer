#ifndef INSTALLERWINDOW_H
#define INSTALLERWINDOW_H

#include "installercore.h"
#include <QWidget>
#include <QMap>
#include <QString>
#include <QProcess>
#include <QPair>

class QLabel;
class QPushButton;
class QComboBox;
class QVBoxLayout;
class QHBoxLayout;
class QButtonGroup;
class QProgressBar;
class QSpacerItem;
class InstallerCore;

class InstallerWindow : public QWidget
{
    Q_OBJECT

public:

    enum class InstallerState
    {
        ReadInstalledPackages,
        Greeting,
        PackageChoose,
        Installing,
        JobComplete
    };

    InstallerWindow(QWidget *parent = nullptr);
    InstallerState state() const noexcept { return m_state; }

    ~InstallerWindow();
private:
    using CoreState = InstallerCore::InstallerCoreState;
    enum ControlButtonId
    {
        BackButton = 0,
        ForwardButton
    };

    /*!
     * \brief Инициализация окна установочника
     */
    void initWindow();

    /*!
     * \brief Инициализация элементов GUI
     */
    void initGui();

    /*!
     * \brief Инициализация ядра установочника
     */
    void initInstallerCore();

    /*!
     * \brief Инициализация текстовых элементов
     */
    void initTextLabels();

    /*!
     * \brief Инициализация меню выбора пакетов
     */
    void initPackageMenu();

    /*!
     * \brief Инициализация шкалы прогресса
     */
    void initProgressBar();

    /*!
     * \brief Инициализация управляющих кнопок
     */
    void initControlButtons();

    /*!
     * \brief Сборка виджетов окна установочника в единый Layout
     */
    void combineWidgets();

    /*!
     * \brief Обработчик события нажатия кнопки вперёд
     */
    void processForwardButtonClick();

    /*!
     * \brief Обработчик события нажатия кнопки назад
     */
    void processBackButtonClick();

    /*!
     * \brief Обновление представления окна
     */
    void updateView();

    /*!
     * \brief Обновление меню пакетов
     */
    void updatePackageMenu();

    /*!
     * \brief Устанавливает GUI состояния чтения установленных в системе пакетов
     */
    void setReadInstalledPackagesStateView();

    /*!
     * \brief Устанавливает GUI состояния приветствия пользователя
     */
    void setGreetingStateView();

    /*!
     * \brief Устанавливает GUI состояния выбора пакета для установки
     */
    void setPackageChooseStateView();

    /*!
     * \brief Устанавливает GUI состояния выполнения процесса установки
     */
    void setInstallingStateView();

    /*!
     * \brief Устанавливает GUI состояния выполненного процесса установки
     */
    void setJobCompleteView();

    QLabel* m_userText; // Текст для взаимодействия с пользователем
    QPushButton* m_backBtn, *m_forwardBtn; // Кнопки управления установщиком
    QComboBox* m_packageMenu; // Выпадайка для выбора пакета
    QLabel* m_installationStatusText; // Текст для текущего статуса установки
    QProgressBar* m_installationProgress; // Шкала прогресса процесса установки
    QLabel* m_installationLogMessage; // Текст для сообщений о ходе процесса установки
    QVBoxLayout* m_installerLayout; // Layout для виджетов в окне установщика
    QHBoxLayout* m_controlButtonsLayout; // Layout для управляющих кнопок установочника
    QButtonGroup* m_controlButtonsGroup; // Группа для агрегации управляющих кнопок установочника
    InstallerCore* m_installerCore; // Ядро установочника
    InstallerState m_state; // Текущее состояние установщика

private slots:
    /*!
     * \brief Обработчик сигнала о нажатии управляющей кнопки
     * \param id - id управляющей кнопки, что была нажата
     */
    void onControlButtonClicked(int id);

    /*!
     * \brief Обработчик сигнала выбора пакета из меню пакетов
     * \param index - индекс выбранного пакета
     */
    void onPackageChosen(int index);

    /*!
     * \brief Обработчик сигнала смены состояния ядра
     * \param newState - новое состояние ядра
     */
    void onCoreStateChanged(InstallerCore::InstallerCoreState newState);

    /*!
     * \brief Обработчик сигнала завершения процесса чтения
     *  установленных в системе пакетов ядром установочника
     */
    void onReadingInstalledPackagesFinished();

    /*!
     * \brief Обработчик сигнала прибытия нового сообщения о ходе процесса установки
     * \param logMessage - сообщение о ходе процесса установки
     */
    void onInstallationLogMessageArrive(const QString& logMessage);

    /*!
     * \brief Обработчик сигнала изменения прогресса процесса установки
     * \param newProgress - новый прогресс процесса устанвоки
     */
    void onInstallationProgressChanged(int newProgress);

    /*!
     * \brief Обработчик сигнала о завершении процесса установки
     */
    void onInstallationFinished();

    /*!
     * \brief Обработчик сигнала возникновения ошибки
     * \param errorMessage - описание возникшей ошибки
     */
    void onErrorOccur(const QString& errorMessage);
};
#endif // INSTALLERWINDOW_H
