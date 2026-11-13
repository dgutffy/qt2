#ifndef REPLACEDIALOG_H
#define REPLACEDIALOG_H

#include <QDialog>

class QLineEdit;
class QCheckBox;
class QRadioButton;

class ReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReplaceDialog(QWidget *parent = nullptr);

signals:
    void findRequested(const QString &text, bool caseSensitive, bool searchUp);
    void replaceRequested(const QString &text, const QString &replacement,
                          bool caseSensitive, bool searchUp);
    void replaceAllRequested(const QString &text, const QString &replacement,
                             bool caseSensitive, bool searchUp);

private slots:
    void onFindClicked();
    void onReplaceClicked();
    void onReplaceAllClicked();

private:
    bool caseSensitive() const;
    bool searchUp() const;

    QLineEdit *m_findEdit;
    QLineEdit *m_replaceEdit;
    QCheckBox *m_caseCheck;
    QRadioButton *m_radioUp;
    QRadioButton *m_radioDown;
};

#endif // REPLACEDIALOG_H
