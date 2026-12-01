#pragma once

#include <QPointer>
#include <QWidget>
#include "profile_editor.h"
#include "ui_edit_extra_core.h"

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditExtraCore;
}
QT_END_NAMESPACE

class EditExtraCore : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditExtraCore(QWidget *parent = nullptr);

    ~EditExtraCore() override;

    void onStart(std::shared_ptr<Configs::Profile> _ent) override;

    bool onEnd() override;

    void bindValidation(Validation::Form &form) override;

private slots:
    void on_as_json_clicked();

private:
    Ui::EditExtraCore *ui;
    std::shared_ptr<Configs::Profile> ent;
    QPointer<Validation::Form> form;
    bool isGoflyway_ = false;
};
