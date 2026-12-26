#include "Crontab.h"
#include "Execute.h"
#include "ExecuteModel.h"

#include <QTest>

class TstExecuteModel : public QObject
{
    Q_OBJECT

private slots:
    void sortKeepsSelectedOccurrence();
    void sortsRepeatedHourByInstant();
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

void TstExecuteModel::sortsRepeatedHourByInstant()
{
    TCommand job("15,45 * * * *", "user", "report", {}, nullptr);
    const QDateTime start(QDate(2026, 11, 1), QTime(5, 45), QTimeZone::utc());

    // During the autumn clock change in New York the later occurrence has
    // an earlier wall time. Supply the labels independently of the host zone.
    auto earlier = std::make_unique<Execute>(&job, start);
    auto later = std::make_unique<Execute>(&job, start.addSecs(1800));
    earlier->exeTime = "01:45 EDT";
    later->exeTime = "01:15 EST";
    std::vector<std::unique_ptr<Execute>> rows;
    rows.push_back(std::move(later));
    rows.push_back(std::move(earlier));

    ExecuteModel model;
    QAbstractItemModel &viewModel = model;
    model.replaceRows(std::move(rows));
    QPersistentModelIndex selection(viewModel.index(0, ExecuteModel::ExeTime));
    QCOMPARE(selection.data().toString(), QStringLiteral("01:45 EDT"));
    viewModel.sort(ExecuteModel::ExeTime, Qt::DescendingOrder);
    QCOMPARE(viewModel.index(0, ExecuteModel::ExeTime).data().toString(), QStringLiteral("01:15 EST"));
    QCOMPARE(selection.row(), 1);
    QCOMPARE(selection.data().toString(), QStringLiteral("01:45 EDT"));
    QCOMPARE(model.highlight(nullptr, &job), 2);
}

QTEST_GUILESS_MAIN(TstExecuteModel)
#include "tst_executemodel.moc"
