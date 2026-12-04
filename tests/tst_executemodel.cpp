#include "Crontab.h"
#include "Execute.h"
#include "ExecuteModel.h"

#include <QTest>

class TstExecuteModel : public QObject
{
    Q_OBJECT

private slots:
    void sortKeepsSelectedOccurrence();
};

void TstExecuteModel::sortKeepsSelectedOccurrence()
{
    TCommand first("@hourly", "user", "z", {}, nullptr);
    TCommand second("@hourly", "user", "a", {}, nullptr);
    const QDateTime start(QDate(2026, 11, 1), QTime(5, 30), QTimeZone::utc());
    std::vector<std::unique_ptr<Execute>> rows;
    rows.push_back(std::make_unique<Execute>(&second, start.addSecs(3600)));
    rows.push_back(std::make_unique<Execute>(&first, start));
    ExecuteModel model;
    QAbstractItemModel &viewModel = model;
    model.replaceRows(std::move(rows));
    QPersistentModelIndex selection(viewModel.index(0, ExecuteModel::Command));
    QCOMPARE(selection.data().toString(), QStringLiteral("z"));
    viewModel.sort(ExecuteModel::Command, Qt::AscendingOrder);
    QCOMPARE(selection.row(), 1);
    QCOMPARE(selection, viewModel.index(1, ExecuteModel::Command));
    QCOMPARE(selection.data().toString(), QStringLiteral("z"));
    QCOMPARE(model.highlight(nullptr, &first), 1);
    viewModel.sort(ExecuteModel::ExeTime, Qt::AscendingOrder);
    QCOMPARE(selection, viewModel.index(0, ExecuteModel::Command));
}

QTEST_GUILESS_MAIN(TstExecuteModel)
#include "tst_executemodel.moc"
