#include "war/war.hpp"

#ifdef PROJECT_WAR_GUI
#include "qt_gui.hpp"
#endif

int main(int argc, char* argv[]) {
#ifdef PROJECT_WAR_GUI
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ProjectWar"));
    QCoreApplication::setApplicationName(QStringLiteral("Battle of Kingdoms"));
    war::ProjectWarWindow window;
    window.show();
    return app.exec();
#else
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    (void)argc;
    (void)argv;
    try {
        war::ConsoleGame game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
#endif
}
