#include "sexdelegate.h"

#include <QComboBox>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    QComboBox *editor = new QComboBox(parent);
    editor->addItem("女");
    editor->addItem("男");
    return editor;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;

    combo->setCurrentIndex(index.data(Qt::EditRole).toInt() == 1 ? 1 : 0);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;

    model->setData(index, combo->currentIndex(), Qt::EditRole);
}

QString SexDelegate::displayText(const QVariant &value, const QLocale &) const
{
    return value.toInt() == 1 ? QString("男") : QString("女");
}
