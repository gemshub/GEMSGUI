//-------------------------------------------------------------------
// $Id: main.cpp 968 2007-12-13 13:23:32Z gems $
//
// Implementation and Declaration of TIntegApp class, function main()
//
// Copyright (C) 1996-2023  S.Dmytriyeva, A.Rysin
//
// This file is part of the GEM-Selektor GUI library which uses the
// Qt v.4 cross-platform App & UI framework (https://qt.io/download-open-source)
// under LGPL v.2.1 (http://www.gnu.org/licenses/lgpl-2.1.html)
//
// This file may be distributed under the GPL v.3 license

//
// See http://gems.web.psi.ch/ for more information
// E-mail gems2.support@psi.ch
//-------------------------------------------------------------------

#ifdef OVERFLOW_EXCEPT
#ifdef __linux__
#include <cfenv>
#elif _MSC_VER
#include <float.h>
#else
#include <cfenv>
#endif
#endif

#include <clocale>
#include <QApplication>
#include <QtWidgets>
#include "GemsMainWindow.h"

class TIntegApp:  public QApplication
{
    // Q_OBJECT

    int argc;
    char** argv;

    void reportError( const QString& title, const QString& text );

    bool _isRunning;
    bool _errorShown = false;
    QString _lastError;
    QElapsedTimer _lastErrorTime;
    QSharedMemory shMemory;

public:
    TIntegApp(int& c, char** v);
    void InitMainWindow();

    /// Reports an error that no other code has caught; the program continues.
    bool notify( QObject* receiver, QEvent* event ) override;
    bool isRunning()
    { return _isRunning; }
};

TIntegApp::TIntegApp(int& c, char** v):
    QApplication(c, v),
    argc(c),
    argv(v)
{
    // Qt takes over the locale of the PC on Linux and macOS. The C functions that read and write
    // numbers in the program and its files need the decimal point.
    std::setlocale( LC_NUMERIC, "C" );

    //std::cout<< "Init TIntegApp " << std::endl;

    shMemory.setKey("gems3");
    if( shMemory.attach())
    {
        _isRunning = true;
    }
    else
    {
        _isRunning = false;
        if( !shMemory.create(10))
        {
            return;
        }
        setStyle(QStyleFactory::create("windows"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/Icons/gems50.png"), QSize(), QIcon::Normal, QIcon::Off);
        setWindowIcon(icon);
    }

    //std::cout<< "End TIntegApp " << std::endl;
}

bool TIntegApp::notify( QObject* receiver, QEvent* event )
{
    QString title = "GEMS error", text;
    try
    {
        return QApplication::notify( receiver, event );
    }
    catch( const TError& err )
    {
        if( !err.title.empty() )
            title = err.title.c_str();
        text = err.mess.c_str();
    }
    catch( const std::exception& err )
    {
        text = QString("Internal error: %1").arg( err.what() );
    }
    catch(...)
    {
        text = "Unknown internal error";
    }
    gui_logger->error( "Error not caught: {}: {}", title.toStdString(), text.toStdString() );
    // the message is shown after this event, in the main thread
    QMetaObject::invokeMethod( this, [this, title, text]() { reportError( title, text ); }, Qt::QueuedConnection );
    return false;
}

void TIntegApp::reportError( const QString& title, const QString& text )
{
    // one message at a time, and not the same one again at once (an error in a repaint comes back each time)
    if( _errorShown || ( text == _lastError && _lastErrorTime.isValid() && _lastErrorTime.elapsed() < 5000 ) )
        return;
    _errorShown = true;
    QMessageBox::critical( activeWindow(), title,
                           text + "\n\nThe last command did not finish. Save your work and start GEM-Selektor again "
                                  "if the program does not behave as usual." );
    _errorShown = false;
    _lastError = text;
    _lastErrorTime.start();
}

void TIntegApp::InitMainWindow()
{
    pVisorImp = new TVisorImp(argc, argv);
    styleHints()->setColorScheme(static_cast<Qt::ColorScheme>(pVisorImp->getColorScheme()));
    pVisorImp->show();
    // init Help Window
    pVisorImp->GetHelp();
}

int main(int argc, char* argv[])
{
    TIntegApp IntegApp(argc, argv);

#if  defined(OVERFLOW_EXCEPT)
#ifdef __linux__
    feenableexcept (FE_DIVBYZERO|FE_OVERFLOW|FE_UNDERFLOW);
#elif _MSC_VER
    _clearfp();
    _controlfp(_controlfp(0, 0) & ~(_EM_INVALID | _EM_ZERODIVIDE | _EM_OVERFLOW),
               _MCW_EM);
#else

#endif
#endif

    if(IntegApp.isRunning())
    {
        gui_logger->critical("gems3: Unable to create second instance.");
        return -2;
    }
    try
    {
        IntegApp.InitMainWindow();

        //std::cout<< "exec IntegApp " << std::endl;
        int res = IntegApp.exec();
        // clear static arrays in our order because they're interdependent
        // and static variables are destructed at random order
        aMod.clear();
        rt.clear();
        aObj.clear();

        delete pVisorImp;
        return res;
    }
    catch(TError& err)
    {
        auto s = err.title;
        s += ": ";
        s += err.mess;
        gui_logger->critical("GEMS fatal error: {}", s);
        QMessageBox::critical(0, "GEMS fatal error", s.c_str());
    }
    catch(const std::exception& err)
    {
        gui_logger->critical("GEMS fatal error: {}", err.what());
        QMessageBox::critical(0, "GEMS fatal error", err.what());
        return -1;
    }
    catch(...)
    {
        gui_logger->critical("gems3: Unknown exception: program aborted");
        return -1;
    }
    return 0;
}

//--------------------- End of main.cpp ---------------------------

