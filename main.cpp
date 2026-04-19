#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QMessageBox>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

// Veritabaný baðlantýsý için global deðiþkenler
SQLHANDLE sqlEnvHandle;
SQLHANDLE sqlConnHandle;

// Veritabanýna baðlanma fonksiyonu
bool connectToDatabase() {
    SQLRETURN retCode;

    // Ortam ve baðlantý handle'larýný ayarla
    if (SQL_SUCCESS != SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &sqlEnvHandle)) {
        return false;
    }
    if (SQL_SUCCESS != SQLSetEnvAttr(sqlEnvHandle, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0)) {
        return false;
    }
    if (SQL_SUCCESS != SQLAllocHandle(SQL_HANDLE_DBC, sqlEnvHandle, &sqlConnHandle)) {
        return false;
    }

    // Baðlantý stringi
    std::wstring connectionString = L"DRIVER={SQL Server};SERVER=localhost;DATABASE=HastaneRandevuSistemi;Trusted_Connection=yes;";
    retCode = SQLDriverConnect(sqlConnHandle, NULL, (SQLWCHAR*)connectionString.c_str(), SQL_NTS, NULL, 0, NULL, SQL_DRIVER_NOPROMPT);
    return (retCode == SQL_SUCCESS || retCode == SQL_SUCCESS_WITH_INFO);
}

// Kullanýcý giriþ arayüzü sýnýfý
class LoginWindow : public QMainWindow {
    Q_OBJECT

private:
    QLineEdit* emailInput;
    QLineEdit* passwordInput;

public:
    LoginWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        QWidget* centralWidget = new QWidget(this);
        QVBoxLayout* layout = new QVBoxLayout(centralWidget);

        // Email Giriþ Alaný
        QLabel* emailLabel = new QLabel("E-posta:", this);
        emailInput = new QLineEdit(this);
        layout->addWidget(emailLabel);
        layout->addWidget(emailInput);

        // Þifre Giriþ Alaný
        QLabel* passwordLabel = new QLabel("Þifre:", this);
        passwordInput = new QLineEdit(this);
        passwordInput->setEchoMode(QLineEdit::Password);
        layout->addWidget(passwordLabel);
        layout->addWidget(passwordInput);

        // Giriþ Butonu
        QPushButton* loginButton = new QPushButton("Giriþ Yap", this);
        layout->addWidget(loginButton);

        // Kayýt Ol Butonu
        QPushButton* registerButton = new QPushButton("Kayýt Ol", this);
        layout->addWidget(registerButton);

        // Signal-Slot Baðlantýlarý
        connect(loginButton, &QPushButton::clicked, this, &LoginWindow::loginUser);
        connect(registerButton, &QPushButton::clicked, this, &LoginWindow::registerUser);

        this->setCentralWidget(centralWidget);
        this->setWindowTitle("Hastane Randevu Sistemi");
        this->resize(400, 300);
    }

private slots:
    void loginUser() {
        QString email = emailInput->text();
        QString password = passwordInput->text();

        if (email.isEmpty() || password.isEmpty()) {
            QMessageBox::warning(this, "Hata", "E-posta ve þifre alanlarý boþ olamaz!");
            return;
        }

        // SQL sorgusu
        std::string query = "SELECT * FROM Hasta WHERE Email = '" + email.toStdString() + "' AND Sifre = '" + password.toStdString() + "';";
        SQLHANDLE sqlStmtHandle;
        SQLAllocHandle(SQL_HANDLE_STMT, sqlConnHandle, &sqlStmtHandle);

        std::vector<SQLWCHAR> wQuery(query.begin(), query.end());
        wQuery.push_back(0); // null-terminator ekle

        SQLRETURN retCode = SQLExecDirect(sqlStmtHandle, wQuery.data(), SQL_NTS);
        if (retCode == SQL_SUCCESS || retCode == SQL_SUCCESS_WITH_INFO) {
            if (SQLFetch(sqlStmtHandle) != SQL_NO_DATA) {
                QMessageBox::information(this, "Baþarýlý", "Giriþ baþarýlý!");
                SQLFreeHandle(SQL_HANDLE_STMT, sqlStmtHandle);
                return;
            }
        }

        QMessageBox::warning(this, "Hata", "Giriþ baþarýsýz!");
        SQLFreeHandle(SQL_HANDLE_STMT, sqlStmtHandle);
    }

    void registerUser() {
        QString email = emailInput->text();
        QString password = passwordInput->text();

        if (email.isEmpty() || password.isEmpty()) {
            QMessageBox::warning(this, "Hata", "E-posta ve þifre alanlarý boþ olamaz!");
            return;
        }

        // SQL sorgusu
        std::string query = "INSERT INTO Hasta (Email, Sifre) VALUES ('" + email.toStdString() + "', '" + password.toStdString() + "');";
        if (executeQuery(query)) {
            QMessageBox::information(this, "Baþarýlý", "Kayýt baþarýlý!");
        }
        else {
            QMessageBox::warning(this, "Hata", "Kayýt yapýlamadý!");
        }
    }
};

// Main fonksiyonu
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    if (!connectToDatabase()) {
        QMessageBox::critical(nullptr, "Hata", "Veritabanýna baðlanýlamadý!");
        return -1;
    }

    LoginWindow window;
    window.show();

    return app.exec();
}