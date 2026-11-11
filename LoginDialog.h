#ifndef FINANCIAL_ASSISTANT_LOGINDIALOG_H
#define FINANCIAL_ASSISTANT_LOGINDIALOG_H

#include <QDialog>
#include <QString>

class QLabel;
class QLineEdit;
class QPushButton;
class ExpenseRepository;

/**
 * @brief Modal login / registration form. Accepts only after the repository
 * has authenticated (or just created) a user, making that user current.
 *
 * The dialog has two modes. The primary button (also triggered by Enter)
 * always performs the action of the current mode, so a new user who types a
 * name and password and presses Enter in "Register" mode really registers.
 */
class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(ExpenseRepository& repository, QWidget* parent = nullptr);
    QString username() const;

private slots:
    void onSubmit();
    void toggleMode();

private:
    void setRegisterMode(bool on);
    void showError(const QString& text);

    ExpenseRepository& m_repo;
    bool         m_registerMode = false;
    QLabel*      m_titleLabel;
    QLineEdit*   m_userEdit;
    QLineEdit*   m_passEdit;
    QLineEdit*   m_confirmEdit;
    QLabel*      m_errorLabel;
    QPushButton* m_submitBtn;
    QPushButton* m_toggleBtn;
};

#endif // FINANCIAL_ASSISTANT_LOGINDIALOG_H
