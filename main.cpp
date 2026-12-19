#include <QApplication>
#include <QButtonGroup>
#include <QColorDialog>
#include <QCheckBox>
#include <QFile>
#include <QMessageBox>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QProcess>
#include <QPushButton>
#include <QStyle>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

class RingPreview final : public QWidget {
public:
    explicit RingPreview(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(145);
    }

    void setColor(const QColor &color) { color_ = color; update(); }
    void setSide(const QString &side) { side_ = side; update(); }
    void setRainbow(bool rainbow) { rainbow_ = rainbow; update(); }
    void setOff(bool off) { off_ = off; update(); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const int radius = qMin(width() / 5, height() / 3);
        const int cy = height() / 2;
        const int leftX = width() / 3;
        const int rightX = width() * 2 / 3;
        drawRing(painter, QPoint(leftX, cy), radius, side_ != "right");
        drawRing(painter, QPoint(rightX, cy), radius, side_ != "left");

        painter.setPen(QColor("#8f9bb3"));
        painter.setFont(QFont("Sans", 9));
        painter.drawText(QRect(leftX - 45, cy + radius + 12, 90, 22),
                         Qt::AlignCenter, QStringLiteral("左灯环"));
        painter.drawText(QRect(rightX - 45, cy + radius + 12, 90, 22),
                         Qt::AlignCenter, QStringLiteral("右灯环"));
    }

private:
    void drawRing(QPainter &painter, const QPoint &center, int radius, bool active) {
        QColor dim("#293247");
        if (off_ || !active) {
            painter.setPen(QPen(dim, 13));
        } else if (rainbow_) {
            QConicalGradient gradient(center, 0);
            gradient.setColorAt(0.00, QColor("#ff3b5c"));
            gradient.setColorAt(0.17, QColor("#ffba38"));
            gradient.setColorAt(0.34, QColor("#31e981"));
            gradient.setColorAt(0.51, QColor("#24c8ff"));
            gradient.setColorAt(0.68, QColor("#5271ff"));
            gradient.setColorAt(0.85, QColor("#d653ff"));
            gradient.setColorAt(1.00, QColor("#ff3b5c"));
            painter.setPen(QPen(QBrush(gradient), 13));
        } else {
            QColor glow = color_;
            glow.setAlpha(65);
            painter.setPen(QPen(glow, 24));
            painter.drawEllipse(center, radius, radius);
            painter.setPen(QPen(color_, 12));
        }
        painter.setBrush(QColor("#111725"));
        painter.drawEllipse(center, radius, radius);
        painter.setPen(QPen(QColor("#44506a"), 2));
        painter.setBrush(QColor("#202a3d"));
        painter.drawEllipse(center, radius - 16, radius - 16);
    }

    QColor color_{"#7c5cff"};
    QString side_{"all"};
    bool rainbow_{true};
    bool off_{false};
};

class MainWindow final : public QWidget {
public:
    MainWindow() {
        setWindowTitle(QStringLiteral("ROG Ally RGB 控制器"));
        resize(660, 645);
        setMinimumSize(600, 595);
        buildUi();
        updatePreview();
    }

private:
    static QFrame *line() {
        auto *frame = new QFrame;
        frame->setFrameShape(QFrame::HLine);
        frame->setObjectName("separator");
        return frame;
    }

    QLabel *fieldLabel(const QString &text) {
        auto *label = new QLabel(text);
        label->setObjectName("fieldLabel");
        return label;
    }

    void buildUi() {
        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(28, 24, 28, 24);
        root->setSpacing(14);

        auto *title = new QLabel(QStringLiteral("ROG ALLY  ·  AURA CONTROL"));
        title->setObjectName("title");
        auto *subtitle = new QLabel(QStringLiteral("摇杆灯环控制面板"));
        subtitle->setObjectName("subtitle");
        root->addWidget(title);
        root->addWidget(subtitle);

        preview_ = new RingPreview;
        preview_->setObjectName("preview");
        root->addWidget(preview_);
        root->addWidget(line());

        auto *selectors = new QHBoxLayout;
        selectors->setSpacing(12);

        auto *modeBox = new QVBoxLayout;
        modeBox->addWidget(fieldLabel(QStringLiteral("灯效")));
        mode_ = new QComboBox;
        mode_->addItem(QStringLiteral("静态"), "solid");
        mode_->addItem(QStringLiteral("呼吸"), "pulse");
        mode_->addItem(QStringLiteral("颜色循环"), "cycle");
        mode_->addItem(QStringLiteral("彩虹旋转"), "rainbow");
        mode_->addItem(QStringLiteral("关闭"), "off");
        mode_->setCurrentIndex(3);
        modeBox->addWidget(mode_);
        selectors->addLayout(modeBox, 1);

        auto *sideBox = new QVBoxLayout;
        sideBox->addWidget(fieldLabel(QStringLiteral("灯环")));
        side_ = new QComboBox;
        side_->addItem(QStringLiteral("两侧"), "all");
        side_->addItem(QStringLiteral("仅左侧"), "left");
        side_->addItem(QStringLiteral("仅右侧"), "right");
        sideBox->addWidget(side_);
        selectors->addLayout(sideBox, 1);

        auto *brightnessBox = new QVBoxLayout;
        brightnessBox->addWidget(fieldLabel(QStringLiteral("亮度")));
        brightness_ = new QComboBox;
        brightness_->addItem(QStringLiteral("低"), "low");
        brightness_->addItem(QStringLiteral("中"), "medium");
        brightness_->addItem(QStringLiteral("高"), "high");
        brightness_->setCurrentIndex(2);
        brightnessBox->addWidget(brightness_);
        selectors->addLayout(brightnessBox, 1);
        root->addLayout(selectors);

        root->addWidget(fieldLabel(QStringLiteral("颜色")));
        auto *colors = new QHBoxLayout;
        colors->setSpacing(9);
        const QList<QColor> presets = {
            QColor("#ff3159"), QColor("#ff9f1c"), QColor("#20df8f"),
            QColor("#19bfff"), QColor("#6f63ff"), QColor("#d94cff"),
            QColor("#ffffff")};
        for (const QColor &color : presets) {
            auto *button = new QPushButton;
            button->setFixedSize(38, 38);
            button->setToolTip(color.name());
            button->setStyleSheet(QString(
                "QPushButton { background:%1; border:3px solid #303a51; "
                "border-radius:19px; } QPushButton:hover { border-color:white; }")
                                      .arg(color.name()));
            connect(button, &QPushButton::clicked, this, [this, color] {
                selectedColor_ = color;
                mode_->setCurrentIndex(mode_->findData("solid"));
                updateColorButton();
                updatePreview();
                apply();
            });
            colors->addWidget(button);
        }
        colorButton_ = new QPushButton(QStringLiteral("自定义…"));
        colorButton_->setMinimumHeight(38);
        connect(colorButton_, &QPushButton::clicked, this, [this] {
            const QColor chosen = QColorDialog::getColor(
                selectedColor_, this, QStringLiteral("选择灯环颜色"));
            if (chosen.isValid()) {
                selectedColor_ = chosen;
                updateColorButton();
                updatePreview();
            }
        });
        colors->addWidget(colorButton_, 1);
        root->addLayout(colors);

        auto *actions = new QHBoxLayout;
        actions->setSpacing(10);
        offButton_ = new QPushButton(QStringLiteral("关闭灯光"));
        offButton_->setObjectName("secondaryButton");
        applyButton_ = new QPushButton(QStringLiteral("应用灯效"));
        applyButton_->setObjectName("primaryButton");
        actions->addWidget(offButton_, 1);
        actions->addWidget(applyButton_, 2);
        root->addLayout(actions);

        auto *sync = new QCheckBox(QStringLiteral("摇杆灯跟随屏幕亮灭"));
        const QString disabled = QDir::homePath() + "/.config/rog-ally-rgb/screen-sync-disabled";
        sync->setChecked(!QFileInfo::exists(disabled));
        sync->setToolTip(QStringLiteral("不单独计时；息屏灭灯，唤屏恢复。首次请对两侧应用一次灯效。"));
        root->addWidget(sync);
        connect(sync, &QCheckBox::toggled, this, [this, sync, disabled](bool enabled) {
            QFile flag(disabled);
            const bool ok = enabled ? (!flag.exists() || flag.remove()) :
                (QDir().mkpath(QFileInfo(disabled).absolutePath()) && flag.open(QIODevice::WriteOnly));
            if (!ok) {
                const QSignalBlocker blocker(sync);
                sync->setChecked(!enabled);
                QMessageBox::warning(this, QStringLiteral("灯光联动"), QStringLiteral("无法保存联动设置。"));
            }
        });


        status_ = new QLabel(QStringLiteral("就绪 · 点击颜色可立即应用"));
        status_->setObjectName("status");
        status_->setAlignment(Qt::AlignCenter);
        root->addWidget(status_);

        process_ = new QProcess(this);
        connect(process_, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
                this, [this](int code, QProcess::ExitStatus) {
                    applyButton_->setEnabled(true);
                    offButton_->setEnabled(true);
                    if (code == 0) {
                        status_->setText(QStringLiteral("✓ 已应用到 ROG Ally"));
                        status_->setProperty("error", false);
                    } else {
                        QString error = QString::fromUtf8(process_->readAllStandardError()).trimmed();
                        if (error.isEmpty()) error = QStringLiteral("控制命令执行失败");
                        status_->setText(QStringLiteral("✕ %1").arg(error));
                        status_->setProperty("error", true);
                    }
                    status_->style()->unpolish(status_);
                    status_->style()->polish(status_);
                });

        connect(mode_, qOverload<int>(&QComboBox::currentIndexChanged),
                this, [this] { updatePreview(); });
        connect(side_, qOverload<int>(&QComboBox::currentIndexChanged),
                this, [this] { updatePreview(); });
        connect(applyButton_, &QPushButton::clicked, this, [this] { apply(); });
        connect(offButton_, &QPushButton::clicked, this, [this] {
            mode_->setCurrentIndex(mode_->findData("off"));
            apply();
        });

        setStyleSheet(R"(
            QWidget { background:#111725; color:#e9edfa; font-family:"Noto Sans CJK SC","Microsoft YaHei",sans-serif; font-size:14px; }
            QLabel#title { color:#8f7dff; font-size:13px; font-weight:700; letter-spacing:2px; }
            QLabel#subtitle { color:white; font-size:25px; font-weight:700; margin-bottom:2px; }
            QWidget#preview { background:#171f30; border:1px solid #2b354b; border-radius:16px; }
            QFrame#separator { color:#293247; }
            QLabel#fieldLabel { color:#9ba7be; font-size:12px; font-weight:600; }
            QComboBox { background:#1b2436; border:1px solid #344059; border-radius:8px; padding:9px 12px; min-height:20px; }
            QComboBox:hover { border-color:#7567ff; }
            QComboBox::drop-down { border:0; width:26px; }
            QComboBox QAbstractItemView { background:#1b2436; selection-background-color:#6958e8; border:1px solid #344059; }
            QPushButton { background:#202a3d; border:1px solid #39455d; border-radius:9px; padding:9px 15px; font-weight:600; }
            QPushButton:hover { background:#2a3650; border-color:#7567ff; }
            QPushButton:disabled { color:#69738a; background:#1a2130; }
            QPushButton#primaryButton { color:white; background:#6958e8; border-color:#8173ff; min-height:25px; }
            QPushButton#primaryButton:hover { background:#7969f4; }
            QPushButton#secondaryButton { color:#ff8297; min-height:25px; }
            QLabel#status { color:#67e8a4; background:#162b27; border:1px solid #275044; border-radius:8px; padding:9px; }
            QLabel#status[error="true"] { color:#ff8b9e; background:#331d27; border-color:#663044; }
        )");
        updateColorButton();
    }

    void updateColorButton() {
        colorButton_->setText(QStringLiteral("自定义  %1").arg(selectedColor_.name().toUpper()));
    }

    void updatePreview() {
        const QString effect = mode_->currentData().toString();
        preview_->setColor(selectedColor_);
        preview_->setSide(side_->currentData().toString());
        preview_->setRainbow(effect == "rainbow" || effect == "cycle");
        preview_->setOff(effect == "off");
    }

    void apply() {
        if (process_->state() != QProcess::NotRunning) return;
        const QString helper = QStringLiteral("/usr/bin/rog-ally-rgb");
        if (!QFileInfo(helper).isExecutable()) {
            status_->setText(QStringLiteral("✕ 未找到 RGB 控制后端：%1").arg(helper));
            status_->setProperty("error", true);
            status_->style()->unpolish(status_);
            status_->style()->polish(status_);
            return;
        }

        const QString effect = mode_->currentData().toString();
        QStringList args{effect, selectedColor_.name().mid(1),
                         "--side", side_->currentData().toString(),
                         "--brightness", brightness_->currentData().toString()};
        applyButton_->setEnabled(false);
        offButton_->setEnabled(false);
        status_->setText(QStringLiteral("正在写入灯效…"));
        status_->setProperty("error", false);
        status_->style()->unpolish(status_);
        status_->style()->polish(status_);
        process_->start(helper, args);
    }

    RingPreview *preview_{};
    QComboBox *mode_{};
    QComboBox *side_{};
    QComboBox *brightness_{};
    QPushButton *colorButton_{};
    QPushButton *applyButton_{};
    QPushButton *offButton_{};
    QLabel *status_{};
    QProcess *process_{};
    QColor selectedColor_{"#7c5cff"};
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setDesktopFileName(QStringLiteral("io.github.Weiming0811.ROGAllyRGB"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("rog-ally-rgb")));
    QApplication::setApplicationName("ROG Ally RGB Controller");
    QApplication::setOrganizationName("ROG Ally Tools");
    MainWindow window;
    window.show();
    return app.exec();
}
