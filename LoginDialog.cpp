#include "LoginDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

#include "ExpenseRepository.h"

LoginDialog::LoginDialog(ExpenseRepository& repository, QWidget* parent)
    : QDialog(parent), m_repo(repository) {
    m_titleLabel = new QLabel(this);
    m_titleLabel->setWordWrap(true);

    m_userEdit = new QLineEdit(this);
    m_userEdit->setPlaceholderText(tr("Username"));
    m_passEdit = new QLineEdit(this);
    m_passEdit->setPlaceholderText(tr("Password"));
    m_passEdit->setEchoMode(QLineEdit::Password);
    m_confirmEdit = new QLineEdit(this);
    m_confirmEdit->setPlaceholderText(tr("Confirm password"));
    m_confirmEdit->setEchoMode(QLineEdit::Password);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet(QStringLiteral("color: #c0392b;"));
    m_errorLabel->setWordWrap(true);

    m_submitBtn = new QPushButton(this);
    m_toggleBtn = new QPushButton(this);
    m_toggleBtn->setFlat(true);
    m_toggleBtn->setAutoDefault(false);  // Enter must never switch modes
    auto* cancelBtn = new QPushButton(tr("Cancel"), this);
    cancelBtn->setAutoDefault(false);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(m_toggleBtn);
    buttons->addStretch();
    buttons->addWidget(cancelBtn);
    buttons->addWidget(m_submitBtn);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_titleLabel);
    layout->addWidget(m_userEdit);
    layout->addWidget(m_passEdit);
    layout->addWidget(m_confirmEdit);
    layout->addWidget(m_errorLabel);
    layout->addLayout(buttons);

    connect(m_submitBtn, &QPushButton::clicked, this, &LoginDialog::onSubmit);
    connect(m_toggleBtn, &QPushButton::clicked, this, &LoginDialog::toggleMode);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    setRegisterMode(false);
}

QString LoginDialog::username() const {
    return m_userEdit->text().trimmed();
}

void LoginDialog::setRegisterMode(bool on) {
    m_registerMode = on;
    setWindowTitle(on ? tr("Create account") : tr("Log in"));
    m_titleLabel->setText(on ? tr("Create a new account. Your expenses are private to it.")
                             : tr("Sign in to see your expenses."));
    m_confirmEdit->setVisible(on);
    m_confirmEdit->clear();
    m_submitBtn->setText(on ? tr("Register") : tr("Log in"));
    m_submitBtn->setDefault(true);
    m_toggleBtn->setText(on ? tr("Have an account? Log in")
                            : tr("No account? Register"));
    m_errorLabel->clear();
    adjustSize();
}

void LoginDialog::toggleMode() {
    setRegisterMode(!m_registerMode);
}

void LoginDialog::showError(const QString& text) {
    // Repository errors look like "[context] message"; show only the message.
    QString msg = text;
    msg.remove(QRegularExpression(QStringLiteral("^\\[[^\\]]*\\]\\s*")));
    m_errorLabel->setText(msg);
}

void LoginDialog::onSubmit() {
    if (m_registerMode) {
        if (m_passEdit->text() != m_confirmEdit->text()) {
            showError(tr("Passwords do not match."));
            return;
        }
        if (m_repo.registerUser(m_userEdit->text(), m_passEdit->text()) < 0) {
            showError(m_repo.lastError());
            return;
        }
    }
    if (m_repo.login(m_userEdit->text(), m_passEdit->text()) > 0) {
        accept();
        return;
    }
    showError(m_registerMode ? m_repo.lastError()
                             : tr("Invalid username or password. "
                                  "New here? Click \"No account? Register\"."));
}
