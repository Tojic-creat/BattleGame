#pragma once
#include "game_session.hpp"
#include "game_command.hpp"
#include "configuration_manager.hpp"
#include "unit_factory.hpp"

namespace war {

inline std::string trim(std::string value) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

inline std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return trim(value);
}
inline int readInt(const std::string& prompt, int defaultValue, int minValue, int maxValue) {
    while (true) {
        std::string input = readLine(prompt);
        if (input.empty()) return defaultValue;
        try {
            std::size_t used = 0;
            int value = std::stoi(input, &used);
            if (used == input.size() && value >= minValue && value <= maxValue) return value;
        } catch (...) {}
        std::cout << "Введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

class ConsoleGame {
public:
    ConsoleGame() : rng_(std::random_device{}()) {}
    void run() {
        bool running = true;
        while (running) {
            std::cout << "\n========== PROJECT WAR (C++) ==========\n"
                      << "1. Новая игра\n2. Загрузить сохранение\n3. Выход\n4. Настройки\n";
            const std::string choice = readLine("Ваш выбор: ");
            if (std::cin.eof()) { running = false; continue; }
            if (choice == "1") startNewGame();
            else if (choice == "2") loadExistingGame();
            else if (choice == "4") settingsMenu();
            else if (choice == "3") running = false;
            else std::cout << "Неизвестный пункт меню.\n";
        }
    }
private:
    std::mt19937 rng_;
    GameCommandInvoker commandInvoker_;

    Army configureArmy(const std::string& label) {
        std::cout << "\n--- Настройка " << label << " ---\n";
        const int budget = readInt("Бюджет (по умолчанию 500): ", 500, 1, 10000);
        std::string name = readLine("Имя армии (Enter = " + label + "): ");
        if (name.empty()) name = label;
        std::string mode = readLine("Способ создания: r — случайно, m — вручную [r]: ");
        if (mode != "m" && mode != "M" && mode != "manual") return UnitFactory::randomArmy(budget, name, rng_);

        while (true) {
            std::cout << "\nКоличество юнитов (0 — пропустить):\n";
            std::map<std::string, int> counts;
            counts["LightInfantry"] = readInt("Лёгкая пехота (25): ", 0, 0, 10000);
            counts["HeavyInfantry"] = readInt("Тяжёлая пехота (50): ", 0, 0, 10000);
            counts["Archer"] = readInt("Лучники (40): ", 0, 0, 10000);
            counts["Healer"] = readInt("Лекари (60): ", 0, 0, 10000);
            counts["Wizard"] = readInt("Маги (60): ", 0, 0, 10000);
            counts["GulyayGorod"] = readInt("Гуляй-город (50): ", 0, 0, 10000);
            try {
                return UnitFactory::manualArmy(budget, name, counts);
            } catch (const std::exception& e) {
                std::cout << "Ошибка сборки армии: " << e.what() << ". Попробуйте ещё раз.\n";
            }
        }
    }

    FormationType chooseFormation() {
        std::cout << "\nПостроение:\n1. Узкий мост\n2. Широкий мост (3 бойца)\n3. Стенка на стенку\n";
        const std::string choice = readLine("Ваш выбор [1]: ");
        if (choice == "2") return FormationType::WideBridge;
        if (choice == "3") return FormationType::Wall;
        return FormationType::Bridge;
    }
    void startNewGame() {
        try {
            Army a = configureArmy("Армия A");
            Army b = configureArmy("Армия B");
            auto formation = chooseFormation();
            std::cout << "\nСозданы армии: " << a.name() << " (" << a.units().size() << " юнитов, " << a.totalCost()
                      << " очков) VS " << b.name() << " (" << b.units().size() << " юнитов, " << b.totalCost() << " очков).\n";
            GameSession session(std::move(a), std::move(b), 0, formation);
            battleMenu(session);
        } catch (const std::exception& e) { std::cout << "Ошибка создания игры: " << e.what() << '\n'; }
    }
    void loadExistingGame() {
        const std::filesystem::path dir = "saved_games";
        if (!std::filesystem::exists(dir)) { std::cout << "Папка saved_games не найдена.\n"; return; }
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator(dir))
            if (entry.is_regular_file() && entry.path().extension() == ".json") files.push_back(entry.path());
        std::sort(files.begin(), files.end());
        if (files.empty()) { std::cout << "Сохранений нет.\n"; return; }
        std::cout << "\nНайденные сохранения:\n";
        for (std::size_t i = 0; i < files.size(); ++i) std::cout << i + 1 << ". " << files[i].filename().string() << '\n';
        int selected = readInt("Номер сохранения (0 — назад): ", 0, 0, static_cast<int>(files.size()));
        if (selected == 0) return;
        try {
            auto state = loadGame(files[static_cast<std::size_t>(selected - 1)]);
            GameSession session(std::move(state.army1), std::move(state.army2), state.round, state.formation);
            std::cout << "Загружен раунд " << session.round << ".\n";
            battleMenu(session);
        } catch (const std::exception& e) { std::cout << "Ошибка загрузки: " << e.what() << '\n'; }
    }
    void settingsMenu() {
        auto& config = ConfigurationManager::instance();
        while (true) {
            std::cout << "\n========== НАСТРОЙКИ ==========\n"
                      << "1. Логирование в damage.log: " << (config.damageLoggingEnabled ? "ВКЛ" : "ВЫКЛ") << '\n'
                      << "2. Звук при смерти: " << (config.deathBeepEnabled ? "ВКЛ" : "ВЫКЛ") << '\n'
                      << "3. Назад\n";
            auto choice = readLine("Ваш выбор: ");
            if (choice == "1") config.damageLoggingEnabled = !config.damageLoggingEnabled;
            else if (choice == "2") config.deathBeepEnabled = !config.deathBeepEnabled;
            else if (choice == "3" || choice.empty()) return;
        }
    }
    static void printArmy(const Army& army, FormationType formation) {
        std::cout << "Армия: " << army.name() << " (живых юнитов: " << army.aliveCount()
                  << ", стоимость: " << army.totalCost() << ")" << (army.defeated() ? " [ПОРАЖЕНИЕ]" : "") << '\n';
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& u = army.units()[i];
            std::string slot;
            if (formation == FormationType::Bridge) slot = "позиция " + std::to_string(i + 1);
            else if (formation == FormationType::WideBridge) slot = "ряд " + std::to_string((i % 3) + 1) + ", место " + std::to_string((i / 3) + 1);
            else slot = "фронт " + std::to_string(i + 1);
            std::cout << "  #" << i + 1 << " " << std::left << std::setw(16) << u->typeName()
                      << " HP " << std::setw(3) << u->health() << '/' << u->maxHealth()
                      << " АТК " << std::setw(2) << u->attackDamage()
                      << " ЗАЩ " << std::setw(2) << u->defense()
                      << " цена " << std::setw(3) << u->cost() << " [" << slot << ']';
            const auto tags = buffList(u);
            if (!tags.empty()) std::cout << " {" << tags << '}';
            std::cout << '\n';
        }
        std::cout << "  Схема: ";
        if (formation == FormationType::Bridge) {
            for (std::size_t i = 0; i < army.units().size(); ++i) std::cout << (i ? " -> " : "") << '[' << i + 1 << ']';
        } else if (formation == FormationType::WideBridge) {
            std::cout << "3 колонны; индексы распределяются по кругу";
        } else {
            std::cout << "все живые юниты на передовой";
        }
        std::cout << "\n\n";
    }
    static void printRecentEvents(const Battlefield& battlefield) {
        if (battlefield.roundLogs().empty()) { std::cout << "Событий в этом раунде нет.\n"; return; }
        std::cout << "События последнего раунда:\n";
        for (const auto& line : battlefield.roundLogs()) std::cout << "  " << line << '\n';
    }
    static void printFullLog(const Battlefield& battlefield) {
        std::cout << "\n========== ПОЛНЫЙ ЖУРНАЛ БОЯ ==========\n";
        if (battlefield.allLogs().empty()) { std::cout << "Журнал пуст.\n"; return; }
        for (const auto& line : battlefield.allLogs()) std::cout << line << '\n';
    }
    static void printBattleState(const GameSession& session) {
#ifdef _WIN32
        std::system("cls");
#else
        // Keep output scroll-friendly in terminals and automated test runs.
#endif
        std::cout << "\n========== PROJECT WAR — БОЙ ==========\n"
                  << "Раунд: " << session.round << " | Построение: " << formationName(session.formation) << "\n\n";
        printArmy(session.army1, session.formation);
        printArmy(session.army2, session.formation);
        printRecentEvents(*session.battlefield);
    }
    void saveSession(const GameSession& session) {
        std::filesystem::create_directories("saved_games");
        std::string name = readLine("Имя файла сохранения (Enter = автоматически): ");
        if (name.empty()) {
            const auto now = std::chrono::system_clock::now();
            const std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm tm{};
#ifdef _WIN32
            localtime_s(&tm, &t);
#else
            localtime_r(&t, &tm);
#endif
            std::ostringstream out; out << "save_" << std::put_time(&tm, "%Y%m%d_%H%M%S"); name = out.str();
        }
        for (char& c : name) if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') c = '_';
        if (name.size() < 5 || name.substr(name.size() - 5) != ".json") name += ".json";
        auto path = std::filesystem::path("saved_games") / name;
        saveGame(path, session.army1, session.army2, session.round, session.formation);
        std::cout << "Игра сохранена: " << path.string() << '\n';
    }
    void changeFormation(GameSession& session) {
        auto value = chooseFormation();
        commandInvoker_.execute(session, std::make_unique<ChangeFormationCommand>(value));
        std::cout << "Построение изменено: " << formationName(value) << '\n';
    }
    void battleMenu(GameSession& session) {
        while (true) {
            printBattleState(session);
            if (session.gameOver()) {
                std::cout << "\n========== ИГРА ОКОНЧЕНА ==========\n";
                if (session.battlefield->isDraw()) std::cout << "Ничья: 10 раундов без изменения суммарного HP.\n";
                else if (session.army1.defeated() && session.army2.defeated()) std::cout << "Ничья: обе армии уничтожены.\n";
                else std::cout << "Победила армия: " << (session.army1.defeated() ? session.army2.name() : session.army1.name()) << '\n';
                std::cout << "1. Вернуться в главное меню\n2. Полный журнал\n3. Выйти из игры\n";
                auto endChoice = readLine("Ваш выбор: ");
                if (endChoice == "2") { printFullLog(*session.battlefield); readLine("Enter — продолжить..."); continue; }
                if (endChoice == "3") std::exit(0);
                return;
            }
            std::cout << "\n1. Следующий раунд\n2. Авто-бой до конца\n3. Полный журнал\n4. Сохранить\n"
                      << "5. Сменить построение\n6. Выйти в главное меню\n7. Отменить действие\n8. Повторить действие\n";
            const std::string choice = readLine("Ваш выбор: ");
            if (std::cin.eof()) return;
            try {
                if (choice == "1") {
                    commandInvoker_.execute(session, std::make_unique<NextRoundCommand>());
                } else if (choice == "2") {
                    while (!session.gameOver()) {
                        commandInvoker_.execute(session, std::make_unique<NextRoundCommand>());
                    }
                    std::cout << "Авто-бой завершён.\n";
                    readLine("Enter — продолжить...");
                } else if (choice == "3") { printFullLog(*session.battlefield); readLine("Enter — продолжить..."); }
                else if (choice == "4") { saveSession(session); readLine("Enter — продолжить..."); }
                else if (choice == "5") changeFormation(session);
                else if (choice == "6" || choice == "") return;
                else if (choice == "7") std::cout << (commandInvoker_.execute(session, std::make_unique<UndoGameCommand>()) ? "Действие отменено.\n" : "Нет действий для отмены.\n");
                else if (choice == "8") std::cout << (commandInvoker_.execute(session, std::make_unique<RedoGameCommand>()) ? "Действие повторено.\n" : "Нет действий для повтора.\n");
                else std::cout << "Неизвестный пункт меню.\n";
            } catch (const std::exception& e) { std::cout << "Ошибка: " << e.what() << '\n'; }
        }
    }
};


} // namespace war
