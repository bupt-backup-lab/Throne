#include "include/ui/profile/edit_extra_core.h"

#include <QFileDialog>
#include <QLineEdit>

#include "include/ui/profile/dialog_edit_profile.h"
#include "include/ui/utils/ValidationForm.h"
#include "include/ui/utils/NativeFileDialog.h"
#include "include/ui/widget/json/JsonEditorDialog.h"

EditExtraCore::EditExtraCore(QWidget *parent) : QWidget(parent),
                                                ui(new Ui::EditExtraCore) {
    ui->setupUi(this);
}

EditExtraCore::~EditExtraCore() {
    delete ui;
}

void EditExtraCore::onStart(std::shared_ptr<Configs::Profile> _ent) {
    this->ent = _ent;

    auto outbound = ent->ExtraCore();
    ui->socks_address->setText(outbound->socksAddress);
    ui->socks_port->setValidator(QRegExpValidator_Number);
    ui->socks_port->setText(Int2String(outbound->socksPort));
    ui->config->setPlainText(outbound->extraCoreConf);
    ui->args->setText(outbound->extraCoreArgs);
    ui->no_logs->setChecked(outbound->noLogs);
    ui->path_combo->addItems(Configs::dataManager->settingsRepo->GetExtraCorePaths());
    ui->path_combo->setCurrentText(outbound->extraCorePath);
    if (!outbound->extraCorePreset.isEmpty() && ui->path_combo->lineEdit() != nullptr) {
        const QString presetPath = outbound->ResolvedExtraCorePath();
        ui->path_combo->lineEdit()->setPlaceholderText(
            presetPath.isEmpty()
                ? tr("Set in Settings > Core, or pick a file here")
                : tr("Using Settings > Core: %1").arg(presetPath));
    }

    connect(ui->path_button, &QPushButton::pressed, this, [=,this]
    {
        auto f = NativeFileDialog::getOpenFileName();
        if (f.isEmpty())
        {
            return;
        }
        if (!QDir::current().relativeFilePath(f).startsWith("../../"))
        {
            f = QDir::current().relativeFilePath(f);
        }
        if (Configs::dataManager->settingsRepo->AddExtraCorePath(f)) ui->path_combo->addItem(f);
        ui->path_combo->setCurrentText(f);
        ui->path_combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        adjustSize();
    });
}

bool EditExtraCore::onEnd() {
    auto outbound = ent->ExtraCore();
    outbound->socksAddress = ui->socks_address->text().trimmed();
    outbound->socksPort = ui->socks_port->text().trimmed().toInt();
    outbound->extraCoreConf = ui->config->toPlainText();
    if (outbound->extraCorePreset == QLatin1String("ssr")) {
        auto obj = QString2QJsonObject(outbound->extraCoreConf);
        if (!obj.isEmpty() && obj.contains(QLatin1String("socks-port"))) {
            obj[QStringLiteral("socks-port")] = outbound->socksPort;
            obj[QStringLiteral("bind-address")] = outbound->socksAddress;
            outbound->extraCoreConf = QJsonObject2QString(obj, false);
        }
    }
    outbound->extraCorePath = ui->path_combo->currentText().trimmed();
    outbound->extraCoreArgs = ui->args->text().trimmed();
    outbound->noLogs = ui->no_logs->isChecked();

    return true;
}

void EditExtraCore::bindValidation(Validation::Form &form) {
    this->form = &form;
    using namespace Validation;
    form.bind(ui->socks_address, Rules::Host(), this);
    form.bind(ui->socks_port, Rules::Port(), this);
    form.bind(ui->path_combo, [this](const QString &text) {
        if (!text.trimmed().isEmpty()) return QString();
        if (ent != nullptr && ent->ExtraCore() != nullptr && !ent->ExtraCore()->extraCorePreset.isEmpty()) {
            return QString();
        }
        return Rules::Required()(text);
    }, this);
    form.bind(ui->args, Configs::Checks::ExtraCoreArgs, this);
    form.addRule({ui->config, ui->args}, [this] {
        return Configs::Checks::ExtraCoreConfigArg(ui->args->text(), ui->config->toPlainText());
    }, this);
}

void EditExtraCore::on_as_json_clicked() {
    auto editor = new JsonEdit::JsonEditorDialog(QString2QJsonObject(ui->config->toPlainText()), this);
    auto result = editor->OpenEditor();
    if (!result.isEmpty()) {
        ui->config->setPlainText(QJsonObject2QString(result, false));
        if (form) form->revalidate(ui->config);
    }
    editor->deleteLater();
}
