#pragma once

#include "war/war.hpp"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QPainter>
#include <QPaintEvent>
#include <QPolygonF>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QSettings>
#include <QTextEdit>
#include <QTextCursor>
#include <QTimer>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <random>
#include <string>
#include <tuple>
#include <vector>

namespace war {

inline QString qstr(const std::string& value) { return QString::fromUtf8(value.c_str()); }

inline QString unitTitle(const std::string& type) {
    if (type == "LightInfantry") return QStringLiteral("Лёгкий пехотинец");
    if (type == "HeavyInfantry") return QStringLiteral("Тяжёлый пехотинец");
    if (type == "Archer") return QStringLiteral("Лучник");
    if (type == "Healer") return QStringLiteral("Целитель");
    if (type == "Wizard") return QStringLiteral("Маг");
    if (type == "GulyayGorod") return QStringLiteral("Гуляй-город");
    return qstr(type);
}

inline QString unitAbility(const std::string& type) {
    if (type == "LightInfantry") return QStringLiteral("Гарантированное усиление соседнего тяжёлого пехотинца");
    if (type == "HeavyInfantry") return QStringLiteral("Высокая защита и здоровье; принимает баффы");
    if (type == "Archer") return QStringLiteral("Дальний выстрел");
    if (type == "Healer") return QStringLiteral("50%: лечит лёгкого/лучника в радиусе 1 клетки");
    if (type == "Wizard") return QStringLiteral("10–15%: клонирует лёгкого/лучника в радиусе 1 клетки");
    if (type == "GulyayGorod") return QStringLiteral("Защитное сооружение");
    return {};
}

inline QString buffTitle(BuffType buff) {
    switch (buff) {
        case BuffType::Shield: return QStringLiteral("ЩИТ");
        case BuffType::Helm: return QStringLiteral("ШЛЕМ");
        case BuffType::Horse: return QStringLiteral("КОНЬ");
        case BuffType::Spear: return QStringLiteral("КОПЬЁ");
    }
    return {};
}

inline QPushButton* makeButton(const QString& text, const QString& kind = "secondary", QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName(kind);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(38);
    return button;
}

inline QLabel* heading(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("heading");
    return label;
}

inline QFrame* makePanel(QWidget* parent = nullptr) {
    auto* frame = new QFrame(parent);
    frame->setObjectName("panel");
    return frame;
}

class BattleSceneWidget final : public QWidget {
public:
    explicit BattleSceneWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(480, 330);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setArmies(const Army* left, const Army* right, FormationType formation) {
        left_ = left;
        right_ = right;
        formation_ = formation;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = rect();
        const qreal w = r.width();
        const qreal h = r.height();

        QLinearGradient sky(0, 0, 0, h);
        sky.setColorAt(0.0, QColor(8, 12, 20));
        sky.setColorAt(0.56, QColor(24, 31, 47));
        sky.setColorAt(1.0, QColor(38, 40, 46));
        p.fillRect(r, sky);

        // Звёзды и силуэт гор — композиция повторяет ночное превью оригинального WPF.
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 38; ++i) {
            const qreal x = std::fmod((i * 83.0 + 29.0), std::max<qreal>(w, 1));
            const qreal y = std::fmod((i * 37.0 + 13.0), std::max<qreal>(h * 0.38, 1));
            p.setBrush(QColor(220, 213, 184, 80 + (i % 4) * 25));
            p.drawEllipse(QPointF(x, y), 1.0 + (i % 3) * 0.35, 1.0 + (i % 3) * 0.35);
        }

        QPolygonF mountains;
        mountains << QPointF(0, h * .51) << QPointF(w * .08, h * .23)
                  << QPointF(w * .18, h * .39) << QPointF(w * .29, h * .13)
                  << QPointF(w * .42, h * .35) << QPointF(w * .55, h * .16)
                  << QPointF(w * .68, h * .40) << QPointF(w * .82, h * .19)
                  << QPointF(w * .95, h * .34) << QPointF(w, h * .42)
                  << QPointF(w, h * .66) << QPointF(0, h * .66);
        p.setBrush(QColor(19, 26, 39));
        p.drawPolygon(mountains);

        // Далёкая крепость справа.
        p.setBrush(QColor(8, 11, 17));
        p.drawRect(QRectF(w * .79, h * .22, w * .105, h * .34));
        p.drawRect(QRectF(w * .815, h * .14, w * .03, h * .10));
        p.drawRect(QRectF(w * .86, h * .17, w * .03, h * .08));
        p.setPen(QPen(QColor(91, 77, 52, 100), 1));
        for (int i = 0; i < 4; ++i)
            p.drawLine(QPointF(w * (.805 + i * .022), h * .27), QPointF(w * (.805 + i * .022), h * .52));

        p.fillRect(QRectF(0, h * .62, w, h * .38), QColor(35, 38, 43));
        p.fillRect(QRectF(0, h * .62, w, h * .105), QColor(49, 50, 53));
        p.setPen(QPen(QColor(112, 94, 60, 65), 1));
        for (int i = 0; i < 16; ++i) {
            const qreal x = i * (w / 15.0);
            p.drawLine(QPointF(x, h * .74), QPointF(x - 25, h));
        }

        // Центральная линия и гербы сторон.
        p.setPen(QPen(QColor(201, 161, 74, 65), 1, Qt::DashLine));
        p.drawLine(QPointF(w * .5, h * .53), QPointF(w * .5, h * .94));
        drawBanner(p, QPointF(w * .16, h * .43), QColor(67, 133, 119));
        drawBanner(p, QPointF(w * .84, h * .43), QColor(153, 71, 58));

        if (left_ || right_) {
            drawArmy(p, left_, true, QColor(93, 169, 148));
            drawArmy(p, right_, false, QColor(196, 103, 82));
        } else {
            drawDemoSoldier(p, QPointF(w * .34, h * .61), QColor(93, 169, 148), QStringLiteral("60/60"), false);
            drawDemoSoldier(p, QPointF(w * .45, h * .61), QColor(93, 169, 148), QStringLiteral("85/120"), true);
            drawFort(p, QPointF(w * .57, h * .62));
            drawDemoSoldier(p, QPointF(w * .69, h * .61), QColor(196, 103, 82), QStringLiteral("105/120"), true);
            drawDemoSoldier(p, QPointF(w * .78, h * .61), QColor(196, 103, 82), QStringLiteral("45/50"), false);
        }

        p.setPen(QColor(210, 180, 112, 165));
        p.setFont(QFont("Segoe UI", 8, QFont::DemiBold));
        p.drawText(QRectF(12, 10, w - 24, 20), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("ХРОНИКИ СРАЖЕНИЙ  ·  ПОЛЕ БОЯ"));
    }

private:
    const Army* left_{nullptr};
    const Army* right_{nullptr};
    FormationType formation_{FormationType::Bridge};

    static void drawBanner(QPainter& p, QPointF center, const QColor& color) {
        p.save();
        p.setPen(QPen(QColor(170, 145, 96), 2));
        p.drawLine(center + QPointF(0, -50), center + QPointF(0, 28));
        QPolygonF flag;
        flag << center + QPointF(1, -49) << center + QPointF(42, -39)
             << center + QPointF(1, -20);
        p.setBrush(color.darker(115));
        p.drawPolygon(flag);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(220, 190, 128, 160));
        p.drawEllipse(center + QPointF(10, -40), 4, 4);
        p.restore();
    }

    static void drawFort(QPainter& p, QPointF base) {
        p.save();
        p.setPen(QPen(QColor(53, 43, 31), 2));
        p.setBrush(QColor(112, 94, 71));
        p.drawRoundedRect(QRectF(base.x() - 25, base.y() - 32, 50, 28), 5, 5);
        p.setBrush(QColor(78, 66, 53));
        p.drawEllipse(QRectF(base.x() - 27, base.y() - 11, 16, 16));
        p.drawEllipse(QRectF(base.x() + 11, base.y() - 11, 16, 16));
        p.setPen(QPen(QColor(195, 165, 111), 2));
        p.drawLine(base + QPointF(0, -31), base + QPointF(0, -50));
        p.restore();
    }

    static void drawDemoSoldier(QPainter& p, QPointF base, const QColor& team, const QString& hp, bool heavy) {
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 65));
        p.drawEllipse(QRectF(base.x() - 18, base.y() - 3, 36, 8));
        p.setBrush(team.darker(155));
        p.drawRoundedRect(QRectF(base.x() - 11, base.y() - 34, 22, 30), 5, 4);
        p.setBrush(QColor(199, 171, 129));
        p.drawEllipse(QRectF(base.x() - 8, base.y() - 49, 16, 16));
        p.setBrush(heavy ? QColor(137, 143, 149) : QColor(85, 94, 105));
        p.drawArc(QRectF(base.x() - 10, base.y() - 52, 20, 18), 0, 180 * 16);
        p.setPen(QPen(QColor(166, 147, 112), 2));
        p.drawLine(base + QPointF(10, -29), base + QPointF(18, -55));
        p.setPen(Qt::NoPen);
        p.setBrush(team);
        p.drawRoundedRect(QRectF(base.x() - 21, base.y() - 22, 10, 18), 3, 3);
        p.setPen(QColor(224, 215, 191));
        p.setFont(QFont("Segoe UI", 7, QFont::Bold));
        p.drawText(QRectF(base.x() - 28, base.y() - 68, 56, 12), Qt::AlignCenter, hp);
        p.restore();
    }

    void drawArmy(QPainter& p, const Army* army, bool left, const QColor& team) const {
        if (!army) return;

        const auto& units = army->units();
        std::vector<std::size_t> livingIndices;
        livingIndices.reserve(units.size());
        for (std::size_t i = 0; i < units.size(); ++i) {
            if (units[i] && units[i]->health() > 0) livingIndices.push_back(i);
        }
        const std::size_t count = livingIndices.size();
        if (count == 0) return;

        const qreal w = p.viewport().width();
        const qreal h = p.viewport().height();
        const qreal centerX = w * 0.5;
        const qreal groundY = h * 0.62;
        const qreal direction = left ? -1.0 : 1.0;

        // Расстановка повторяет правила исходного BattleCanvas.cs:
        // Bridge       — одна колонна, юниты следуют друг за другом;
        // WideBridge   — три колонны, в каждой бойцы стоят друг за другом;
        // Wall         — две вертикальные линии напротив друг друга.
        if (formation_ == FormationType::Wall) {
            const std::size_t leftCount = left_ ? static_cast<std::size_t>(left_->aliveCount()) : count;
            const std::size_t rightCount = right_ ? static_cast<std::size_t>(right_->aliveCount()) : count;
            const std::size_t maxRows = std::max(leftCount, rightCount);

            constexpr qreal spriteWidth = 64.0;
            constexpr qreal spriteHeight = 78.0;
            constexpr qreal centerGap = 75.0;
            constexpr qreal minVerticalStep = 24.0;

            const qreal availableHeight = h * 0.88;
            qreal verticalStep = maxRows > 1
                ? availableHeight / static_cast<qreal>(maxRows)
                : spriteHeight + 4.0;
            verticalStep = std::max(verticalStep, minVerticalStep);
            const qreal totalHeight = verticalStep * static_cast<qreal>(maxRows);
            const qreal startY = (h - totalHeight) * 0.5 + 4.0;

            // Центры спрайтов стоят на одинаковом расстоянии от центральной линии.
            const qreal x = centerX + (left ? -1.0 : 1.0) * (centerGap + spriteWidth * 0.5);
            for (std::size_t row = 0; row < count; ++row) {
                const auto& unit = units[livingIndices[row]];
                const qreal y = startY + verticalStep * static_cast<qreal>(row) + spriteHeight;
                if (unit->typeName() == "GulyayGorod") {
                    drawFort(p, QPointF(x, y));
                } else {
                    drawSoldier(p, QPointF(x, y), team, *unit, left);
                }
            }
            return;
        }

        // На мостах передняя линия находится около центра поля, а следующие
        // бойцы располагаются дальше от центра с фиксированным шагом.
        const std::size_t columns = formation_ == FormationType::WideBridge ? 3u : 1u;
        std::size_t depthCount = (count + columns - 1) / columns;
        if (formation_ == FormationType::WideBridge) {
            depthCount = 0;
            for (const std::size_t index : livingIndices)
                depthCount = std::max(depthCount, army->wideDepthAt(index) + 1);
        }
        const qreal centerGap = std::min<qreal>(80.0, w * 0.10);
        const qreal maxOutwardDistance = std::max<qreal>(24.0, w * 0.43 - centerGap - 22.0);
        qreal depthStep = depthCount > 1
            ? std::min<qreal>(72.0, maxOutwardDistance / static_cast<qreal>(depthCount - 1))
            : 72.0;
        depthStep = std::max<qreal>(24.0, depthStep);

        constexpr qreal laneSpacing = 58.0;
        for (std::size_t rank = 0; rank < count; ++rank) {
            const std::size_t i = livingIndices[rank];
            const auto& unit = units[i];

            std::size_t depth = rank;
            qreal y = groundY;
            if (formation_ == FormationType::WideBridge) {
                const std::size_t lane = army->wideLaneAt(i);
                depth = army->wideDepthAt(i);
                // Три параллельные линии: верхняя, центральная и нижняя.
                y = groundY + (static_cast<qreal>(lane) - 1.0) * laneSpacing;
            }

            const qreal x = centerX + direction * (centerGap + depthStep * static_cast<qreal>(depth));
            if (unit->typeName() == "GulyayGorod") {
                drawFort(p, QPointF(x, y));
            } else {
                drawSoldier(p, QPointF(x, y), team, *unit, left);
            }
        }
    }

    static void drawSoldier(QPainter& p, QPointF base, const QColor& team, const Unit& unit, bool left) {
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 75));
        p.drawEllipse(QRectF(base.x() - 15, base.y() - 2, 30, 7));
        const QString type = qstr(unit.typeName());
        QColor cloth = team.darker(145);
        if (type == "Wizard") cloth = QColor(76, 71, 122);
        if (type == "Healer") cloth = QColor(116, 111, 87);
        if (type == "Archer") cloth = QColor(77, 105, 77);
        if (type == "HeavyInfantry") cloth = QColor(101, 111, 123);
        p.setBrush(cloth);
        p.drawRoundedRect(QRectF(base.x() - 9, base.y() - 32, 18, 29), 4, 4);
        p.setBrush(QColor(202, 173, 135));
        p.drawEllipse(QRectF(base.x() - 7, base.y() - 46, 14, 14));
        p.setBrush(type == "Wizard" ? QColor(78, 67, 133) : QColor(112, 120, 128));
        p.drawPie(QRectF(base.x() - 9, base.y() - 49, 18, 17), 0, 180 * 16);
        p.setPen(QPen(QColor(197, 177, 142), 2));
        const qreal direction = left ? 1.0 : -1.0;
        if (type == "Archer") {
            p.drawArc(QRectF(base.x() + direction * 7 - 3, base.y() - 38, 13, 22), left ? -80 * 16 : 100 * 16, 160 * 16);
        } else {
            p.drawLine(base + QPointF(direction * 8, -25), base + QPointF(direction * 16, -51));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(team);
        if (type == "HeavyInfantry" || type == "LightInfantry")
            p.drawRoundedRect(QRectF(base.x() - direction * 15 - 4, base.y() - 28, 9, 17), 3, 3);

        // Индикатор здоровья.
        const QRectF hpBg(base.x() - 17, base.y() - 61, 34, 4);
        p.setBrush(QColor(36, 30, 27));
        p.drawRoundedRect(hpBg, 2, 2);
        QColor hpColor = unit.health() * 1.0 / std::max(1, unit.maxHealth()) > .5
                             ? QColor(115, 171, 115) : QColor(190, 105, 75);
        p.setBrush(hpColor);
        p.drawRoundedRect(QRectF(hpBg.x(), hpBg.y(), hpBg.width() * unit.health() / std::max(1, unit.maxHealth()), hpBg.height()), 2, 2);
        p.setPen(QColor(232, 222, 201));
        p.setFont(QFont("Segoe UI", 7, QFont::DemiBold));
        p.drawText(QRectF(base.x() - 27, base.y() - 75, 54, 11), Qt::AlignCenter,
                   QStringLiteral("%1/%2").arg(unit.health()).arg(unit.maxHealth()));
        p.restore();
    }
};

class ProjectWarWindow final : public QMainWindow, public IGameObserver {
public:
    ProjectWarWindow() : rng_(std::random_device{}()) {
        QSettings savedSettings;
        auto& audioConfig = ConfigurationManager::instance();
        audioConfig.deathBeepEnabled = savedSettings.value(QStringLiteral("audio/deathSoundEnabled"), true).toBool();
        audioConfig.deathSoundPath = savedSettings.value(QStringLiteral("audio/deathSoundPath")).toString().toUtf8().toStdString();

        setWindowTitle(QStringLiteral("Battle of Kingdoms — Project War"));
        setMinimumSize(1050, 700);
        resize(1280, 820);
        auto* central = new QWidget(this);
        auto* root = new QVBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        auto* titleBar = new QWidget(central);
        titleBar->setObjectName("titleBar");
        titleBar->setFixedHeight(42);
        auto* titleLayout = new QHBoxLayout(titleBar);
        titleLayout->setContentsMargins(18, 0, 12, 0);
        auto* title = new QLabel(QStringLiteral("BATTLE OF KINGDOMS"), titleBar);
        title->setObjectName("brand");
        titleLayout->addWidget(title);
        titleLayout->addStretch();
        auto* minimize = makeButton(QStringLiteral("—"), "title", titleBar);
        auto* maximize = makeButton(QStringLiteral("□"), "title", titleBar);
        auto* close = makeButton(QStringLiteral("✕"), "title", titleBar);
        minimize->setFixedWidth(42); maximize->setFixedWidth(42); close->setFixedWidth(42);
        titleLayout->addWidget(minimize); titleLayout->addWidget(maximize); titleLayout->addWidget(close);
        connect(minimize, &QPushButton::clicked, this, &QWidget::showMinimized);
        connect(maximize, &QPushButton::clicked, this, [this] { isMaximized() ? showNormal() : showMaximized(); });
        connect(close, &QPushButton::clicked, this, &QWidget::close);

        pages_ = new QStackedWidget(central);
        root->addWidget(titleBar);
        root->addWidget(pages_, 1);
        setCentralWidget(central);
        setStyleSheet(globalStyle());

        auto* menu = createMenuPage();
        pages_->addWidget(menu);
        pages_->setCurrentWidget(menu);
        autoBattleTimer_.setInterval(180);
        connect(&autoBattleTimer_, &QTimer::timeout, this, [this] {
            if (!session_ || session_->gameOver()) {
                autoBattleTimer_.stop();
                if (autoBattleButton_) autoBattleButton_->setText(QStringLiteral("АВТОБОЙ ДО КОНЦА"));
                refreshBattle();
                return;
            }
            commandInvoker_.execute(*session_, std::make_unique<NextRoundCommand>());
        });
    }

    ~ProjectWarWindow() override {
        if (session_) session_->removeObserver(this);
    }

    void onGameEvent(const GameEvent&) override {
        // Observer callback: the game session notifies the GUI after state changes.
        refreshBattle();
    }

private:
    QStackedWidget* pages_{nullptr};
    std::unique_ptr<GameSession> session_;
    GameCommandInvoker commandInvoker_;
    Army builderA_{"Армия А"};
    Army builderB_{"Армия Б"};
    int budget_{500};
    FormationType builderFormation_{FormationType::Bridge};
    std::mt19937 rng_;
    QTimer autoBattleTimer_;
    BattleSceneWidget* battleScene_{nullptr};
    QTextEdit* battleLog_{nullptr};
    QLabel* roundLabel_{nullptr};
    QLabel* armyALabel_{nullptr};
    QLabel* armyBLabel_{nullptr};
    QLabel* battleStatus_{nullptr};
    QPushButton* autoBattleButton_{nullptr};
    QListWidget* armyAList_{nullptr};
    QListWidget* armyBList_{nullptr};
    QLabel* armyACost_{nullptr};
    QLabel* armyBCost_{nullptr};

    static QString globalStyle() {
        return QStringLiteral(R"(
            QWidget { background:#10141d; color:#ddd5c4; font-family:'Segoe UI'; font-size:13px; }
            QWidget#titleBar { background:#090d15; border-bottom:1px solid #443a29; }
            QLabel#brand { color:#c9a14a; font-weight:700; letter-spacing:2px; font-size:12px; }
            QLabel#heading { color:#d5b46b; font-family:'Georgia'; font-size:25px; font-weight:700; }
            QLabel#subheading { color:#9b927f; letter-spacing:2px; font-size:10px; }
            QLabel#muted { color:#958d7d; }
            QFrame#panel, QGroupBox { background:#171e2a; border:1px solid #353b45; }
            QGroupBox { margin-top:14px; padding:12px; color:#c9a14a; font-weight:700; }
            QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 6px; }
            QPushButton { border:1px solid #4a4d4e; border-radius:3px; padding:9px 14px; color:#ded6c7; background:#202936; }
            QPushButton:hover { border-color:#c9a14a; background:#293343; }
            QPushButton:pressed { background:#101720; }
            QPushButton#primary { color:#17130c; background:#c9a14a; border:1px solid #e0bd6a; font-weight:700; }
            QPushButton#primary:hover { background:#dfb95e; }
            QPushButton#gold { color:#17130c; background:#95743b; border:1px solid #c9a14a; font-weight:700; }
            QPushButton#title { padding:4px; border:0; background:transparent; color:#9b927f; }
            QPushButton#title:hover { background:#293343; color:#e2d3ae; }
            QLineEdit, QSpinBox, QListWidget, QTextEdit { background:#0c1119; border:1px solid #3c424b; border-radius:3px; padding:7px; selection-background-color:#806331; }
            QProgressBar { background:#090d15; border:1px solid #49433a; height:8px; text-align:center; }
            QProgressBar::chunk { background:#87a889; }
            QRadioButton { spacing:7px; color:#c4b99f; }
            QRadioButton::indicator { width:14px; height:14px; }
            QCheckBox { spacing:8px; }
            QScrollArea { border:0; }
            QScrollBar:vertical { width:10px; background:#111722; }
            QScrollBar::handle:vertical { background:#414854; min-height:24px; border-radius:4px; }
        )");
    }

    QWidget* createMenuPage() {
        auto* page = new QWidget;
        auto* layout = new QHBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        auto* left = new QWidget(page);
        left->setFixedWidth(390);
        left->setStyleSheet("background:#0b1018; border-right:1px solid #3a3429;");
        auto* panel = new QVBoxLayout(left);
        panel->setContentsMargins(42, 50, 42, 34);
        panel->setSpacing(13);
        auto* title = new QLabel(QStringLiteral("Битва\nКоролевств"), left);
        title->setStyleSheet("color:#c9a14a; font-family:Georgia; font-size:48px; font-weight:bold; line-height:1.1;");
        auto* subtitle = new QLabel(QStringLiteral("Х Р О Н И К И   С Р А Ж Е Н И Й"), left);
        subtitle->setObjectName("subheading");
        auto* description = new QLabel(QStringLiteral("Соберите армию в рамках бюджета, выберите построение и поведите её в бой под знамёна своего рода."), left);
        description->setWordWrap(true);
        description->setStyleSheet("color:#928b7d; font-size:13px; line-height:1.5; margin-top:18px;");
        panel->addWidget(title);
        panel->addWidget(subtitle);
        panel->addWidget(description);
        panel->addStretch();

        auto* newGame = makeButton(QStringLiteral("Ⅰ     НОВАЯ ИГРА                              ›"), "primary", left);
        auto* load = makeButton(QStringLiteral("Ⅱ     ЗАГРУЗИТЬ ИГРУ                       ›"), "secondary", left);
        auto* settings = makeButton(QStringLiteral("Ⅲ     НАСТРОЙКИ                              ›"), "secondary", left);
        auto* exit = makeButton(QStringLiteral("Ⅳ     ВЫХОД                                     ›"), "secondary", left);
        panel->addWidget(newGame); panel->addWidget(load); panel->addWidget(settings); panel->addWidget(exit);
        panel->addSpacing(24);
        auto* version = new QLabel(QStringLiteral("V 1.0  ·  PROJECT WAR  ·  C++20"), left);
        version->setStyleSheet("color:#655f54; font-size:9px; letter-spacing:1px;");
        panel->addWidget(version);

        auto* preview = new BattleSceneWidget(page);
        layout->addWidget(left);
        layout->addWidget(preview, 1);
        connect(newGame, &QPushButton::clicked, this, [this] { showSetupPage(); });
        connect(load, &QPushButton::clicked, this, [this] { loadGameFromDialog(); });
        connect(settings, &QPushButton::clicked, this, [this] { showSettingsPage(); });
        connect(exit, &QPushButton::clicked, this, &QWidget::close);
        return page;
    }

    void addPage(QWidget* page) {
        pages_->addWidget(page);
        pages_->setCurrentWidget(page);
    }

    void showSetupPage() {
        auto* page = new QWidget;
        auto* outer = new QVBoxLayout(page);
        outer->setContentsMargins(55, 42, 55, 42);
        outer->addWidget(heading(QStringLiteral("Подготовка к сражению")));
        auto* sub = new QLabel(QStringLiteral("Задайте названия сторон и общий бюджет каждой армии."));
        sub->setObjectName("muted");
        outer->addWidget(sub);
        outer->addStretch();
        auto* formPanel = makePanel(page);
        formPanel->setMaximumWidth(700);
        auto* form = new QFormLayout(formPanel);
        form->setContentsMargins(28, 28, 28, 28);
        form->setVerticalSpacing(20);
        auto* nameA = new QLineEdit(QStringLiteral("Армия А"), formPanel);
        auto* nameB = new QLineEdit(QStringLiteral("Армия Б"), formPanel);
        auto* budget = new QSpinBox(formPanel);
        budget->setRange(1, 10000); budget->setValue(500); budget->setSuffix(QStringLiteral(" очков"));
        form->addRow(QStringLiteral("Название первой армии"), nameA);
        form->addRow(QStringLiteral("Название второй армии"), nameB);
        form->addRow(QStringLiteral("Бюджет каждой армии"), budget);
        outer->addWidget(formPanel, 0, Qt::AlignHCenter);
        outer->addStretch();
        auto* buttons = new QHBoxLayout;
        auto* back = makeButton(QStringLiteral("← В ГЛАВНОЕ МЕНЮ"));
        auto* next = makeButton(QStringLiteral("ПЕРЕЙТИ К СБОРКЕ АРМИЙ  →"), "primary");
        buttons->addWidget(back); buttons->addStretch(); buttons->addWidget(next);
        outer->addLayout(buttons);
        connect(back, &QPushButton::clicked, this, [this] { showMenu(); });
        connect(next, &QPushButton::clicked, this, [this, nameA, nameB, budget] {
            budget_ = budget->value();
            builderA_ = Army(nameA->text().trimmed().isEmpty() ? "Армия А" : nameA->text().trimmed().toStdString());
            builderB_ = Army(nameB->text().trimmed().isEmpty() ? "Армия Б" : nameB->text().trimmed().toStdString());
            builderFormation_ = FormationType::Bridge;
            showBuilderPage();
        });
        addPage(page);
    }

    QWidget* createArmyColumn(bool isA) {
        auto* panel = makePanel();
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(14, 14, 14, 14);
        auto* title = new QLabel(isA ? qstr(builderA_.name()) : qstr(builderB_.name()));
        title->setStyleSheet(isA ? "color:#7db6a3; font-family:Georgia; font-weight:bold; font-size:19px;" : "color:#d18b75; font-family:Georgia; font-weight:bold; font-size:19px;");
        auto* cost = new QLabel;
        if (isA) armyACost_ = cost; else armyBCost_ = cost;
        auto* list = new QListWidget;
        list->setMinimumHeight(290);
        if (isA) armyAList_ = list; else armyBList_ = list;
        auto* remove = makeButton(QStringLiteral("УДАЛИТЬ ВЫБРАННОГО"));
        auto* random = makeButton(QStringLiteral("СЛУЧАЙНАЯ АРМИЯ"), "gold");
        auto* doctrine = new QComboBox;
        doctrine->addItem(QStringLiteral("Сбалансированная доктрина"));
        doctrine->addItem(QStringLiteral("Оборонительная доктрина"));
        doctrine->setToolTip(QStringLiteral(
            "Абстрактная фабрика создаёт семейство юнитов. Сбалансированная: лучник 25, лекарь 10, маг 10%. "
            "Оборонительная: лучник 30, лекарь 12, маг 15%."));
        auto* controls = new QHBoxLayout;
        controls->addWidget(remove); controls->addWidget(random);
        layout->addWidget(title); layout->addWidget(cost); layout->addWidget(list, 1);
        layout->addWidget(doctrine); layout->addLayout(controls);
        connect(remove, &QPushButton::clicked, this, [this, isA, list] { removeSelectedUnit(isA, list->currentRow()); });
        connect(random, &QPushButton::clicked, this, [this, isA, doctrine] {
            Army& army = isA ? builderA_ : builderB_;
            const std::string name = army.name();
            if (doctrine->currentIndex() == 0) {
                const BalancedArmyFactory factory;
                army = UnitFactory::randomArmy(budget_, name, rng_, factory);
            } else {
                const DefensiveArmyFactory factory;
                army = UnitFactory::randomArmy(budget_, name, rng_, factory);
            }
            refreshBuilder();
        });
        return panel;
    }

    void showBuilderPage() {
        auto* page = new QWidget;
        auto* root = new QVBoxLayout(page);
        root->setContentsMargins(18, 18, 18, 18);
        root->setSpacing(12);
        auto* top = new QHBoxLayout;
        top->addWidget(heading(QStringLiteral("Сборка армий")));
        top->addStretch();
        auto* budget = new QLabel(QStringLiteral("БЮДЖЕТ: %1 ОЧКОВ НА СТОРОНУ").arg(budget_));
        budget->setStyleSheet("color:#c9a14a; font-weight:700; letter-spacing:1px;");
        top->addWidget(budget);
        root->addLayout(top);

        auto* columns = new QHBoxLayout;
        columns->setSpacing(12);
        auto* colA = createArmyColumn(true);
        auto* catalog = makePanel();
        auto* catalogLayout = new QVBoxLayout(catalog);
        catalogLayout->setContentsMargins(14, 14, 14, 14);
        catalogLayout->addWidget(heading(QStringLiteral("Доступные юниты")));
        auto* tip = new QLabel(QStringLiteral("Добавляйте бойцов в любую армию. Стоимость не должна превышать бюджет."));
        tip->setObjectName("muted"); tip->setWordWrap(true);
        catalogLayout->addWidget(tip);
        const std::array<std::tuple<std::string, int, int, int, int>, 6> types{{
            {"HeavyInfantry", 120, 25, 15, 50}, {"LightInfantry", 60, 15, 5, 25},
            {"Archer", 50, 10, 3, 40}, {"Healer", 60, 4, 5, 60},
            {"Wizard", 50, 7, 4, 60}, {"GulyayGorod", 200, 0, 10, 50}
        }};
        for (const auto& [type, hp, atk, def, cost] : types) {
            auto* card = new QFrame(catalog);
            card->setObjectName("panel");
            auto* row = new QHBoxLayout(card);
            row->setContentsMargins(9, 6, 9, 6);
            auto* detailBox = new QVBoxLayout;
            auto* name = new QLabel(unitTitle(type)); name->setStyleSheet("font-weight:700; color:#ded2b9;");
            auto* stats = new QLabel(QStringLiteral("HP %1  ·  АТК %2  ·  ЗАЩ %3  ·  %4 очков\n%5").arg(hp).arg(atk).arg(def).arg(cost).arg(unitAbility(type)));
            stats->setStyleSheet("color:#928b7d; font-size:10px;");
            detailBox->addWidget(name); detailBox->addWidget(stats);
            row->addLayout(detailBox, 1);
            auto* addA = makeButton(QStringLiteral("+ А"), "secondary"); addA->setFixedWidth(54);
            auto* addB = makeButton(QStringLiteral("+ Б"), "secondary"); addB->setFixedWidth(54);
            row->addWidget(addA); row->addWidget(addB);
            connect(addA, &QPushButton::clicked, this, [this, type] { addUnit(true, type); });
            connect(addB, &QPushButton::clicked, this, [this, type] { addUnit(false, type); });
            catalogLayout->addWidget(card);
        }
        catalogLayout->addStretch();
        auto* colB = createArmyColumn(false);
        colA->setMinimumWidth(245); colB->setMinimumWidth(245); catalog->setMinimumWidth(430);
        columns->addWidget(colA, 3); columns->addWidget(catalog, 5); columns->addWidget(colB, 3);
        root->addLayout(columns, 1);

        auto* bottomPanel = makePanel();
        auto* bottom = new QHBoxLayout(bottomPanel);
        bottom->setContentsMargins(12, 8, 12, 8);
        bottom->addWidget(new QLabel(QStringLiteral("ПОСТРОЕНИЕ:")));
        auto* group = new QButtonGroup(bottomPanel);
        auto* narrow = new QRadioButton(QStringLiteral("Узкий мост"));
        auto* wide = new QRadioButton(QStringLiteral("Широкий мост · 3 бойца"));
        auto* wall = new QRadioButton(QStringLiteral("Стенка на стенку"));
        narrow->setChecked(true);
        group->addButton(narrow, 0); group->addButton(wide, 1); group->addButton(wall, 2);
        bottom->addWidget(narrow); bottom->addWidget(wide); bottom->addWidget(wall); bottom->addStretch();
        auto* back = makeButton(QStringLiteral("← НАЗАД"));
        auto* start = makeButton(QStringLiteral("НАЧАТЬ БОЙ  →"), "primary");
        bottom->addWidget(back); bottom->addWidget(start);
        root->addWidget(bottomPanel);
        connect(narrow, &QRadioButton::toggled, this, [this](bool checked) { if (checked) builderFormation_ = FormationType::Bridge; });
        connect(wide, &QRadioButton::toggled, this, [this](bool checked) { if (checked) builderFormation_ = FormationType::WideBridge; });
        connect(wall, &QRadioButton::toggled, this, [this](bool checked) { if (checked) builderFormation_ = FormationType::Wall; });
        connect(back, &QPushButton::clicked, this, [this] { showSetupPage(); });
        connect(start, &QPushButton::clicked, this, [this] {
            if (builderA_.units().empty() || builderB_.units().empty()) {
                QMessageBox::warning(this, QStringLiteral("Армии не готовы"), QStringLiteral("В каждой армии должен быть хотя бы один юнит."));
                return;
            }
            session_ = std::make_unique<GameSession>(std::move(builderA_), std::move(builderB_), 0, builderFormation_);
            session_->addObserver(this);
            showBattlePage();
        });
        refreshBuilder();
        addPage(page);
    }

    void addUnit(bool isA, const std::string& type) {
        Army& army = isA ? builderA_ : builderB_;
        try {
            auto unit = UnitFactory::create(type);
            if (army.totalCost() + unit->cost() > budget_) {
                QMessageBox::warning(this, QStringLiteral("Превышен бюджет"), QStringLiteral("Нельзя добавить юнита: бюджет армии будет превышен."));
                return;
            }
            army.add(std::move(unit));
            refreshBuilder();
        } catch (const std::exception& e) {
            QMessageBox::critical(this, QStringLiteral("Ошибка"), qstr(e.what()));
        }
    }

    void removeSelectedUnit(bool isA, int row) {
        if (row < 0) return;
        Army& army = isA ? builderA_ : builderB_;
        auto& units = army.units();
        if (static_cast<std::size_t>(row) >= units.size()) return;
        units.erase(units.begin() + row);
        refreshBuilder();
    }

    void refreshBuilder() {
        if (!armyAList_ || !armyBList_) return;
        armyAList_->clear(); armyBList_->clear();
        auto populate = [](QListWidget* list, const Army& army) {
            for (std::size_t i = 0; i < army.units().size(); ++i) {
                const auto& unit = army.units()[i];
                QString row = QStringLiteral("%1. %2  ·  %3/%4 HP  ·  %5 очков")
                    .arg(static_cast<qulonglong>(i + 1)).arg(unitTitle(unit->typeName())).arg(unit->health())
                    .arg(unit->maxHealth()).arg(unit->cost());
                const auto buffs = buffList(unit);
                if (!buffs.empty()) row += QStringLiteral("  ·  ") + qstr(buffs);
                list->addItem(row);
            }
        };
        populate(armyAList_, builderA_); populate(armyBList_, builderB_);
        if (armyACost_) armyACost_->setText(QStringLiteral("%1 / %2 очков  ·  %3 бойцов").arg(builderA_.totalCost()).arg(budget_).arg(builderA_.units().size()));
        if (armyBCost_) armyBCost_->setText(QStringLiteral("%1 / %2 очков  ·  %3 бойцов").arg(builderB_.totalCost()).arg(budget_).arg(builderB_.units().size()));
    }

    void showBattlePage() {
        auto* page = new QWidget;
        auto* root = new QVBoxLayout(page);
        root->setContentsMargins(12, 12, 12, 12); root->setSpacing(8);
        auto* header = new QHBoxLayout;
        roundLabel_ = new QLabel; roundLabel_->setStyleSheet("color:#c9a14a; font-family:Georgia; font-size:22px; font-weight:bold;");
        armyALabel_ = new QLabel; armyALabel_->setStyleSheet("color:#7db6a3; font-weight:700;");
        armyBLabel_ = new QLabel; armyBLabel_->setStyleSheet("color:#d18b75; font-weight:700;");
        header->addWidget(roundLabel_); header->addStretch(); header->addWidget(armyALabel_); header->addSpacing(16); header->addWidget(armyBLabel_);
        root->addLayout(header);

        auto* playRow = new QHBoxLayout;
        battleScene_ = new BattleSceneWidget(page);
        auto* side = makePanel(page); side->setFixedWidth(230);
        auto* sideLayout = new QVBoxLayout(side); sideLayout->setContentsMargins(12, 12, 12, 12);
        auto* moveHead = new QLabel(QStringLiteral("ХОД")); moveHead->setStyleSheet("color:#c9a14a; font-weight:700; letter-spacing:2px;");
        auto* next = makeButton(QStringLiteral("СЛЕДУЮЩИЙ ХОД"), "primary");
        autoBattleButton_ = makeButton(QStringLiteral("АВТОБОЙ ДО КОНЦА"), "gold");
        sideLayout->addWidget(moveHead); sideLayout->addWidget(next); sideLayout->addWidget(autoBattleButton_);
        auto* history = new QLabel(QStringLiteral("ИСТОРИЯ")); history->setStyleSheet("color:#c9a14a; font-weight:700; letter-spacing:2px; margin-top:10px;");
        sideLayout->addWidget(history);
        auto* historyRow = new QHBoxLayout;
        auto* undo = makeButton(QStringLiteral("↶ ОТМЕНА")); auto* redo = makeButton(QStringLiteral("↷ ПОВТОР"));
        historyRow->addWidget(undo); historyRow->addWidget(redo); sideLayout->addLayout(historyRow);
        auto* fullLog = makeButton(QStringLiteral("ПОЛНЫЙ ЖУРНАЛ"));
        sideLayout->addWidget(fullLog);

        // The ability catalogue is always visible, even when the current armies
        // do not contain a unit that can activate one of these abilities.
        auto* abilityTitle = new QLabel(QStringLiteral("СПЕЦИАЛЬНЫЕ СПОСОБНОСТИ"));
        abilityTitle->setStyleSheet("color:#c9a14a; font-weight:700; letter-spacing:1px; margin-top:10px;");
        auto* abilityInfo = new QLabel(
            QStringLiteral("Лёгкий пехотинец — усиливает соседнего тяжёлого (если есть свободный бафф).\n"
                           "Лучник — стреляет по противнику.\n"
                           "Лекарь — 50% шанс вылечить лёгкого/лучника рядом (1 клетка).\n"
                           "Маг — 10–15% шанс создать копию лёгкого/лучника рядом (1 клетка; зависит от доктрины)."));
        abilityInfo->setWordWrap(true);
        abilityInfo->setStyleSheet("color:#c4cbd5; font-size:10px; line-height:1.2; padding:5px; background:#111925; border:1px solid #303b4b; border-radius:4px;");
        sideLayout->addWidget(abilityTitle);
        sideLayout->addWidget(abilityInfo);

        auto* controls = new QLabel(QStringLiteral("УПРАВЛЕНИЕ")); controls->setStyleSheet("color:#c9a14a; font-weight:700; letter-spacing:2px; margin-top:10px;");
        sideLayout->addWidget(controls);
        auto* save = makeButton(QStringLiteral("СОХРАНИТЬ")); auto* formation = makeButton(QStringLiteral("СМЕНИТЬ ПОСТРОЕНИЕ"));
        auto* back = makeButton(QStringLiteral("← В МЕНЮ"));
        sideLayout->addWidget(save); sideLayout->addWidget(formation); sideLayout->addStretch(); sideLayout->addWidget(back);
        playRow->addWidget(battleScene_, 1); playRow->addWidget(side);
        root->addLayout(playRow, 4);

        auto* logPanel = makePanel(page);
        auto* logLayout = new QVBoxLayout(logPanel); logLayout->setContentsMargins(12, 8, 12, 8);
        auto* logTitle = new QLabel(QStringLiteral("ЖУРНАЛ СОБЫТИЙ"));
        logTitle->setStyleSheet("color:#c9a14a; font-weight:700; letter-spacing:2px; font-size:10px;");
        battleStatus_ = new QLabel;
        battleStatus_->setStyleSheet("color:#d5b46b; font-weight:700;");
        battleLog_ = new QTextEdit; battleLog_->setReadOnly(true); battleLog_->setMaximumHeight(125);
        logLayout->addWidget(logTitle); logLayout->addWidget(battleStatus_); logLayout->addWidget(battleLog_);
        root->addWidget(logPanel, 1);

        connect(next, &QPushButton::clicked, this, [this] {
            if (session_) commandInvoker_.execute(*session_, std::make_unique<NextRoundCommand>());
        });
        connect(autoBattleButton_, &QPushButton::clicked, this, [this] {
            if (autoBattleTimer_.isActive()) {
                autoBattleTimer_.stop();
                autoBattleButton_->setText(QStringLiteral("АВТОБОЙ ДО КОНЦА"));
            } else if (session_ && !session_->gameOver()) {
                autoBattleButton_->setText(QStringLiteral("ОСТАНОВИТЬ АВТОБОЙ"));
                autoBattleTimer_.start();
            }
        });
        connect(undo, &QPushButton::clicked, this, [this] {
            if (session_) { autoBattleTimer_.stop(); commandInvoker_.execute(*session_, std::make_unique<UndoGameCommand>()); }
        });
        connect(redo, &QPushButton::clicked, this, [this] {
            if (session_) { autoBattleTimer_.stop(); commandInvoker_.execute(*session_, std::make_unique<RedoGameCommand>()); }
        });
        connect(fullLog, &QPushButton::clicked, this, [this] { showFullLog(); });
        connect(save, &QPushButton::clicked, this, [this] { saveCurrentGame(); });
        connect(formation, &QPushButton::clicked, this, [this] { chooseBattleFormation(); });
        connect(back, &QPushButton::clicked, this, [this] { autoBattleTimer_.stop(); showMenu(); });
        refreshBattle();
        addPage(page);
    }

    void refreshBattle() {
        if (!session_ || !battleScene_) return;
        battleScene_->setArmies(&session_->army1, &session_->army2, session_->formation);
        if (roundLabel_) roundLabel_->setText(QStringLiteral("РАУНД %1  ·  %2").arg(session_->round).arg(qstr(formationName(session_->formation))));
        if (armyALabel_) armyALabel_->setText(QStringLiteral("%1  ·  %2/%3 HP")
            .arg(qstr(session_->army1.name())).arg(session_->army1.totalHealth()).arg(session_->army1.units().size()));
        if (armyBLabel_) armyBLabel_->setText(QStringLiteral("%1  ·  %2/%3 HP")
            .arg(qstr(session_->army2.name())).arg(session_->army2.totalHealth()).arg(session_->army2.units().size()));
        if (battleLog_) {
            const auto& logs = session_->battlefield->allLogs();
            QString text;
            const std::size_t start = logs.size() > 14 ? logs.size() - 14 : 0;
            for (std::size_t i = start; i < logs.size(); ++i) text += qstr(logs[i]) + '\n';
            battleLog_->setPlainText(text);
            QTextCursor cursor = battleLog_->textCursor(); cursor.movePosition(QTextCursor::End); battleLog_->setTextCursor(cursor);
        }
        if (battleStatus_) {
            if (session_->gameOver()) {
                if (session_->battlefield->isDraw() || (session_->army1.defeated() && session_->army2.defeated()))
                    battleStatus_->setText(QStringLiteral("⚖  НИЧЬЯ — сражение завершено"));
                else {
                    const auto& winner = session_->army1.defeated() ? session_->army2 : session_->army1;
                    battleStatus_->setText(QStringLiteral("✦  ПОБЕДА: %1").arg(qstr(winner.name())));
                }
                if (autoBattleTimer_.isActive()) autoBattleTimer_.stop();
                if (autoBattleButton_) autoBattleButton_->setText(QStringLiteral("АВТОБОЙ ДО КОНЦА"));
            } else battleStatus_->setText(QStringLiteral("СРАЖЕНИЕ ПРОДОЛЖАЕТСЯ"));
        }
    }

    void saveCurrentGame() {
        if (!session_) return;
        const QString file = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить сражение"),
            QStringLiteral("saved_games/save_game.json"), QStringLiteral("Сохранения Project War (*.json)"));
        if (file.isEmpty()) return;
        try {
            saveGame(file.toStdString(), session_->army1, session_->army2, session_->round, session_->formation);
            QMessageBox::information(this, QStringLiteral("Сохранено"), QStringLiteral("Игра сохранена."));
        } catch (const std::exception& e) {
            QMessageBox::critical(this, QStringLiteral("Ошибка сохранения"), qstr(e.what()));
        }
    }

    void loadGameFromDialog() {
        const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("Загрузить сражение"),
            QStringLiteral("saved_games"), QStringLiteral("Сохранения Project War (*.json)"));
        if (file.isEmpty()) return;
        try {
            auto saved = loadGame(file.toStdString());
            session_ = std::make_unique<GameSession>(std::move(saved.army1), std::move(saved.army2), saved.round, saved.formation);
            session_->addObserver(this);
            showBattlePage();
        } catch (const std::exception& e) {
            QMessageBox::critical(this, QStringLiteral("Ошибка загрузки"), qstr(e.what()));
        }
    }

    void chooseBattleFormation() {
        if (!session_) return;
        const QStringList options{QStringLiteral("Узкий мост"), QStringLiteral("Широкий мост (3 бойца)"), QStringLiteral("Стенка на стенку")};
        bool ok = false;
        const QString selected = QInputDialog::getItem(this, QStringLiteral("Построение"), QStringLiteral("Выберите боевое построение:"), options, static_cast<int>(session_->formation), false, &ok);
        if (!ok) return;
        commandInvoker_.execute(*session_, std::make_unique<ChangeFormationCommand>(parseFormation(selected.toStdString())));
    }

    void showFullLog() {
        if (!session_) return;
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Полный журнал сражения"));
        dialog.resize(820, 560);
        auto* layout = new QVBoxLayout(&dialog);
        auto* text = new QTextEdit(&dialog); text->setReadOnly(true);
        QString contents;
        for (const auto& line : session_->battlefield->allLogs()) contents += qstr(line) + '\n';
        text->setPlainText(contents);
        layout->addWidget(text);
        auto* close = makeButton(QStringLiteral("ЗАКРЫТЬ"), "primary", &dialog);
        layout->addWidget(close);
        connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }

    void showSettingsPage() {
        auto* page = new QWidget;
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(55, 42, 55, 42);
        layout->addWidget(heading(QStringLiteral("Настройки")));
        auto* panel = makePanel(page);
        panel->setMaximumWidth(650);
        auto* form = new QVBoxLayout(panel);
        form->setContentsMargins(24, 24, 24, 24);
        auto* logging = new QCheckBox(QStringLiteral("Записывать события урона в damage.log"));
        auto* beep = new QCheckBox(QStringLiteral("Воспроизводить звук при гибели юнита"));
        logging->setChecked(ConfigurationManager::instance().damageLoggingEnabled);
        beep->setChecked(ConfigurationManager::instance().deathBeepEnabled);
        form->addWidget(logging);
        form->addWidget(beep);

        auto* soundHelp = new QLabel(QStringLiteral("Свой звук смерти: выберите WAV-файл. Он будет воспроизводиться вместо системного сигнала."));
        soundHelp->setWordWrap(true);
        soundHelp->setStyleSheet("color:#aaa18f; font-size:11px;");
        form->addWidget(soundHelp);

        auto* soundFileLabel = new QLabel;
        soundFileLabel->setWordWrap(true);
        soundFileLabel->setStyleSheet("color:#d5b46b; background:#0c1119; border:1px solid #3c424b; padding:8px;");
        auto refreshSoundLabel = [soundFileLabel] {
            const auto& path = ConfigurationManager::instance().deathSoundPath;
            soundFileLabel->setText(path.empty() ? QStringLiteral("Используется системный сигнал")
                                                  : QString::fromUtf8(path.c_str()));
        };
        refreshSoundLabel();
        form->addWidget(soundFileLabel);

        auto* soundButtons = new QHBoxLayout;
        auto* chooseSound = makeButton(QStringLiteral("ВЫБРАТЬ WAV…"), "secondary");
        auto* previewSound = makeButton(QStringLiteral("ПРОСЛУШАТЬ"), "secondary");
        auto* clearSound = makeButton(QStringLiteral("СБРОСИТЬ"), "secondary");
        soundButtons->addWidget(chooseSound);
        soundButtons->addWidget(previewSound);
        soundButtons->addWidget(clearSound);
        form->addLayout(soundButtons);

        layout->addWidget(panel, 0, Qt::AlignHCenter);
        layout->addStretch();
        auto* back = makeButton(QStringLiteral("← В ГЛАВНОЕ МЕНЮ"), "primary");
        layout->addWidget(back, 0, Qt::AlignLeft);
        connect(logging, &QCheckBox::toggled, this, [](bool checked) { ConfigurationManager::instance().damageLoggingEnabled = checked; });
        connect(beep, &QCheckBox::toggled, this, [](bool checked) {
            ConfigurationManager::instance().deathBeepEnabled = checked;
            QSettings settings; settings.setValue(QStringLiteral("audio/deathSoundEnabled"), checked);
        });
        connect(chooseSound, &QPushButton::clicked, this, [this, refreshSoundLabel] {
            const auto& currentPath = ConfigurationManager::instance().deathSoundPath;
            const QString startPath = currentPath.empty() ? QString{} : QString::fromUtf8(currentPath.c_str());
            const QString selected = QFileDialog::getOpenFileName(this, QStringLiteral("Выберите звук гибели"),
                startPath, QStringLiteral("WAV audio (*.wav)"));
            if (selected.isEmpty()) return;
            ConfigurationManager::instance().deathSoundPath = selected.toUtf8().toStdString();
            QSettings settings;
            settings.setValue(QStringLiteral("audio/deathSoundPath"), selected);
            settings.sync();
            refreshSoundLabel();
        });
        connect(previewSound, &QPushButton::clicked, this, [] { playDeathSound(true); });
        connect(clearSound, &QPushButton::clicked, this, [refreshSoundLabel] {
            ConfigurationManager::instance().deathSoundPath.clear();
            QSettings settings;
            settings.remove(QStringLiteral("audio/deathSoundPath"));
            settings.sync();
            refreshSoundLabel();
        });
        connect(back, &QPushButton::clicked, this, [this] { showMenu(); });
        addPage(page);
    }

    void showMenu() {
        auto* menu = createMenuPage();
        pages_->addWidget(menu);
        pages_->setCurrentWidget(menu);
    }
};

} // namespace war
