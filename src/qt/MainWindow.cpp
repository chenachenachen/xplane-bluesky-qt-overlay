#include "MainWindow.h"
#include <QVBoxLayout>
#include <QStatusBar>
#include <QLabel>
#include <QHBoxLayout>
#include <QScreen>
#include <QApplication>
#include <QShowEvent>
#include <QHideEvent>
#include <QCloseEvent>
#include <QTimer>
#include <QDebug>
#include <QMouseEvent>
#include <QEvent>
#include <QPushButton>
#ifdef Q_OS_MACOS
#include <objc/objc.h>
#include <objc/message.h>
#include <objc/runtime.h>
#endif

// Window construction and component wiring
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {

    m_aircraftManager = new AircraftManager(this);

    m_xplaneReceiver  = new XPlaneReceiver(m_aircraftManager, this);
    m_blueSkyComm     = new BlueSkyCommunicator(m_aircraftManager, this);
    m_displayWidget   = new TrafficDisplayWidget(m_aircraftManager, this);
    
    m_quitButton = nullptr;

    setupOverlayWindow();
    setupUI();

    // Ownship state comes directly from XPlaneConnect; traffic snapshots come
    // from the Python/BlueSky bridge on a separate UDP port.
    m_xplaneReceiver->startListening(49009);
    m_blueSkyComm->startListening(49004);

    m_keepOnTopTimer = new QTimer(this);
    connect(m_keepOnTopTimer, &QTimer::timeout, this, &MainWindow::onKeepOnTop);
    m_keepOnTopTimer->start(500);


    ensureOnTop();
}

MainWindow::~MainWindow() {}

// Overlay window behavior
void MainWindow::setupOverlayWindow() {
    Qt::WindowFlags flags = Qt::Window |
                           Qt::FramelessWindowHint |
                           Qt::WindowStaysOnTopHint |
                           Qt::WindowDoesNotAcceptFocus;
    
    setWindowFlags(flags);
    
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    
    setFocusPolicy(Qt::NoFocus);
    
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    
    
    statusBar()->hide();
    
    QScreen *screen = QApplication::primaryScreen();
    if (screen) {
        QRect screenGeometry = screen->geometry();
        setGeometry(0, 0, screenGeometry.width(), screenGeometry.height());
    } else {
        setGeometry(0, 0, 1920, 1080);
    }
    
    setStyleSheet("QMainWindow { background: transparent; }");
    
#ifdef Q_OS_MACOS
    QTimer::singleShot(100, this, [this]() {
        WId winId = this->winId();
        if (winId) {
            void* nsView = reinterpret_cast<void*>(winId);
            
            SEL windowSel = sel_registerName("window");
            typedef void* (*GetWindowFunc)(void*, SEL);
            void* nsWindow = ((GetWindowFunc)objc_msgSend)(nsView, windowSel);
            
            if (nsWindow) {
                qDebug() << "macOS API setup: nsWindow obtained";
                
                
                
                SEL respondsToSel = sel_registerName("respondsToSelector:");
                typedef bool (*RespondsToSelectorFunc)(void*, SEL, SEL);
                
                SEL setCanBecomeKeySel = sel_registerName("setCanBecomeKey:");
                if (respondsToSel && setCanBecomeKeySel) {
                    bool responds = ((RespondsToSelectorFunc)objc_msgSend)(nsWindow, respondsToSel, setCanBecomeKeySel);
                    if (responds) {
                        typedef void (*SetCanBecomeKeyFunc)(void*, SEL, bool);
                        ((SetCanBecomeKeyFunc)objc_msgSend)(nsWindow, setCanBecomeKeySel, false);
                        qDebug() << "macOS API setup: setCanBecomeKey(false) called - window cannot become key window";
                    } else {
                        qDebug() << "macOS API setup: setCanBecomeKey: not supported by QNSWindow";
                    }
                }
                
                SEL setCanBecomeMainSel = sel_registerName("setCanBecomeMain:");
                if (respondsToSel && setCanBecomeMainSel) {
                    bool responds = ((RespondsToSelectorFunc)objc_msgSend)(nsWindow, respondsToSel, setCanBecomeMainSel);
                    if (responds) {
                        typedef void (*SetCanBecomeMainFunc)(void*, SEL, bool);
                        ((SetCanBecomeMainFunc)objc_msgSend)(nsWindow, setCanBecomeMainSel, false);
                        qDebug() << "macOS API setup: setCanBecomeMain(false) called - window cannot become main window";
                    } else {
                        qDebug() << "macOS API setup: setCanBecomeMain: not supported by QNSWindow";
                    }
                }
                
                SEL orderFrontSel = sel_registerName("orderFront:");
                if (orderFrontSel) {
                    typedef void (*OrderFrontFunc)(void*, SEL, void*);
                    ((OrderFrontFunc)objc_msgSend)(nsWindow, orderFrontSel, nullptr);
                    qDebug() << "macOS API setup: orderFront called";
                }
                
                SEL setHidesOnDeactivateSel = sel_registerName("setHidesOnDeactivate:");
                if (setHidesOnDeactivateSel) {
                    typedef void (*SetHidesOnDeactivateFunc)(void*, SEL, bool);
                    ((SetHidesOnDeactivateFunc)objc_msgSend)(nsWindow, setHidesOnDeactivateSel, false);
                    qDebug() << "macOS API setup: setHidesOnDeactivate(false) called";
                }
                
                SEL setLevelSel = sel_registerName("setLevel:");
                if (setLevelSel) {
                    typedef void (*SetLevelFunc)(void*, SEL, long);
                    ((SetLevelFunc)objc_msgSend)(nsWindow, setLevelSel, 2002);
                    qDebug() << "macOS API setup: setLevel(2002) called";
                }
                
                SEL setCollectionBehaviorSel = sel_registerName("setCollectionBehavior:");
                if (setCollectionBehaviorSel) {
                    typedef void (*SetCollectionBehaviorFunc)(void*, SEL, unsigned long);
                    ((SetCollectionBehaviorFunc)objc_msgSend)(nsWindow, setCollectionBehaviorSel, 17);
                    qDebug() << "macOS API setup: setCollectionBehavior(17) called";
                }
            } else {
                qDebug() << "macOS API setup: Failed to get nsWindow";
            }
        }
    });
#endif
}

// Window-level maintenance
void MainWindow::ensureOnTop() {
    if (!isVisible()) {
        qDebug() << "ensureOnTop: Window not visible, calling show()";
        show();
    }
    
#ifdef Q_OS_MACOS
    WId winId = this->winId();
    if (winId) {
        void* nsView = reinterpret_cast<void*>(winId);
        SEL windowSel = sel_registerName("window");
        typedef void* (*GetWindowFunc)(void*, SEL);
        void* nsWindow = ((GetWindowFunc)objc_msgSend)(nsView, windowSel);
        if (nsWindow) {
            SEL orderFrontSel = sel_registerName("orderFront:");
            if (orderFrontSel) {
                typedef void (*OrderFrontFunc)(void*, SEL, void*);
                ((OrderFrontFunc)objc_msgSend)(nsWindow, orderFrontSel, nullptr);
            }
        }
    }
#endif
    
    Qt::WindowFlags flags = windowFlags();
    if (!(flags & Qt::WindowStaysOnTopHint)) {
        qDebug() << "ensureOnTop: Adding WindowStaysOnTopHint";
        flags |= Qt::WindowStaysOnTopHint;
        setWindowFlags(flags);
        show();
    }
    
}


// ==========================================
// UI
// ==========================================
void MainWindow::setupUI() {
    setWindowTitle("Qt X-Plane Overlay");

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setAttribute(Qt::WA_TranslucentBackground, true);
    centralWidget->setFocusPolicy(Qt::NoFocus);
    centralWidget->setStyleSheet("background: transparent;");
    setCentralWidget(centralWidget);
    
    centralWidget->installEventFilter(this);
    
    installEventFilter(this);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QHBoxLayout *statusLayout = new QHBoxLayout();

    QLabel *xplaneStatus   = new QLabel("XP: --", this);
    QLabel *blueskyStatus  = new QLabel("BS: UDP", this);
    
    xplaneStatus->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    xplaneStatus->setFocusPolicy(Qt::NoFocus);
    blueskyStatus->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    blueskyStatus->setFocusPolicy(Qt::NoFocus);

    QString style =
        "QLabel { background-color: rgba(0,0,0,150); color: white; "
        "padding: 4px; border-radius: 4px; font-weight: bold;}";

    xplaneStatus->setStyleSheet(style);
    blueskyStatus->setStyleSheet(style);

    statusLayout->addWidget(xplaneStatus);
    statusLayout->addWidget(blueskyStatus);
    statusLayout->addStretch();
    statusLayout->setContentsMargins(20, 20, 20, 20);

    mainLayout->addLayout(statusLayout);
    mainLayout->addWidget(m_displayWidget, 1);
    
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->setContentsMargins(20, 0, 20, 20);
    
    m_quitButton = new QPushButton("Quit", this);
    m_quitButton->setFocusPolicy(Qt::StrongFocus);
    m_quitButton->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    m_quitButton->setMinimumSize(120, 40);
    m_quitButton->setMaximumSize(120, 40);
    
    QString buttonStyle =
        "QPushButton { "
        "background-color: rgba(0, 0, 0, 180); "
        "color: #ff4444; "
        "border: 2px solid #ff4444; "
        "border-radius: 6px; "
        "font-weight: bold; "
        "font-size: 14px; "
        "padding: 6px; "
        "}"
        "QPushButton:hover { "
        "background-color: rgba(255, 68, 68, 100); "
        "color: white; "
        "}"
        "QPushButton:pressed { "
        "background-color: rgba(255, 68, 68, 150); "
        "}";
    m_quitButton->setStyleSheet(buttonStyle);
    
    connect(m_quitButton, &QPushButton::clicked, this, &MainWindow::requestQuit);
    
    bottomLayout->addWidget(m_quitButton);
    bottomLayout->addStretch();
    
    mainLayout->addLayout(bottomLayout);

    connect(m_xplaneReceiver, &XPlaneReceiver::connectionStatusChanged,
            [xplaneStatus](bool ok) {
                xplaneStatus->setText(ok ? "XP: OK" : "XP: --");
            });

    
    installEventFilter(this);
}

// Periodic overlay maintenance
void MainWindow::onKeepOnTop() {
    if (!isVisible()) {
        show();
    }
    ensureOnTop();
    
    QTimer::singleShot(50, this, [this]() {
        if (!isVisible()) {
            show();
            ensureOnTop();
        }
    });
}

// Window and input events
void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    ensureOnTop();
    
    QTimer::singleShot(50, this, [this]() {
        if (!isVisible()) {
            show();
        }
        ensureOnTop();
    });
}

void MainWindow::closeEvent(QCloseEvent *event) {
    QMainWindow::closeEvent(event);
}

void MainWindow::requestQuit() {
    QApplication::quit();
}

void MainWindow::hideEvent(QHideEvent *event) {
    QTimer::singleShot(10, this, [this]() {
        if (!isVisible()) {
            show();
            ensureOnTop();
        }
    });
    QMainWindow::hideEvent(event);
}

void MainWindow::changeEvent(QEvent *event) {
    if (event->type() == QEvent::WindowStateChange || 
        event->type() == QEvent::ActivationChange) {
        qDebug() << "changeEvent: Window state changed, isActiveWindow() =" << isActiveWindow();
        
        if (isActiveWindow()) {
            qDebug() << "changeEvent: Window became active, preventing activation and switching focus back";
            
#ifdef Q_OS_MACOS
            WId winId = this->winId();
            if (winId) {
                void* nsView = reinterpret_cast<void*>(winId);
                SEL windowSel = sel_registerName("window");
                typedef void* (*GetWindowFunc)(void*, SEL);
                void* nsWindow = ((GetWindowFunc)objc_msgSend)(nsView, windowSel);
                if (nsWindow) {
                    SEL resignKeyWindowSel = sel_registerName("resignKeyWindow");
                    if (resignKeyWindowSel) {
                        typedef void (*ResignKeyWindowFunc)(void*, SEL);
                        ((ResignKeyWindowFunc)objc_msgSend)(nsWindow, resignKeyWindowSel);
                        qDebug() << "changeEvent: Called resignKeyWindow";
                    }
                }
            }
#endif
        }
    }
    
    QMainWindow::changeEvent(event);
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        return false;
    }
    
    if (event->type() == QEvent::ShortcutOverride) {
        return false;
    }
    
    QWidget *cw = centralWidget();
    if (obj == cw && cw && 
        (event->type() == QEvent::MouseButtonPress || 
         event->type() == QEvent::MouseButtonRelease ||
         event->type() == QEvent::MouseMove ||
         event->type() == QEvent::MouseButtonDblClick)) {
        
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        
        if (m_quitButton && m_quitButton->isVisible() && m_quitButton->parentWidget()) {
            QPoint widgetPos = mouseEvent->pos();
            QPoint buttonPos = m_quitButton->pos();
            QRect buttonRect(buttonPos, m_quitButton->size());
            
            if (buttonRect.contains(widgetPos)) {
                QPoint buttonLocalPos = widgetPos - buttonPos;
                QMouseEvent *buttonEvent = new QMouseEvent(
                    mouseEvent->type(),
                    buttonLocalPos,
                    mouseEvent->globalPos(),
                    mouseEvent->button(),
                    mouseEvent->buttons(),
                    mouseEvent->modifiers()
                );
                QApplication::postEvent(m_quitButton, buttonEvent);
                
                return true;
            }
        }
        
        return true;
    }
    
    if (event->type() == QEvent::WindowActivate) {
        qDebug() << "WindowActivate event: Window activated, but should not accept focus";
        return false;
    }
    
    return QMainWindow::eventFilter(obj, event);
}

bool MainWindow::event(QEvent *event) {
    if (event->type() == QEvent::KeyPress || 
        event->type() == QEvent::KeyRelease ||
        event->type() == QEvent::ShortcutOverride ||
        event->type() == QEvent::Shortcut) {
        qDebug() << "MainWindow::event: Keyboard event intercepted at window level (type:" << event->type() << "), ignoring";
        return false;
    }
    
    return QMainWindow::event(event);
}

