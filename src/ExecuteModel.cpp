/*
   Copyright (C) 2005 korewaisai
   korewaisai@yahoo.co.jp

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License
   as published by the Free Software Foundation; either version 2
   of the License, or (at your option) any later version.
*/
#include "ExecuteModel.h"

#include <QtGui>

#include "Crontab.h"
#include "Execute.h"

ExecuteModel::ExecuteModel(QObject *parent)
    : QAbstractItemModel(parent)
{
}

ExecuteModel::~ExecuteModel() = default;

QVariant ExecuteModel::data(const QModelIndex &index, int role) const
{
    if (index.isValid()) {
        if (role == Qt::DisplayRole) {
            auto *e = static_cast<Execute *>(index.internalPointer());
            switch (index.column()) {
            case 0:
                return e->exeTime;
            case 1:
                return e->tCommands->getTime();
            case 2:
                return e->tCommands->getUser();
            case 3:
                return e->tCommands->getCommand();
            }
        } else if (role == Qt::BackgroundRole) {
            auto *e = static_cast<Execute *>(index.internalPointer());
            switch (e->sel) {
            case 1:
                return QColor(229, 241, 255);
            case 2:
                return QColor(208, 255, 241);
            }
        } else if (role == Qt::ForegroundRole) {
            auto *e = static_cast<Execute *>(index.internalPointer());
            if (index.column() == 0 && e->flag != 0) {
                return QColor(189, 55, 44);
            } else {
                switch (e->sel) {
                case 1:
                    return QColor(0, 25, 0);
                case 2:
                    return QColor(35, 0, 0);
                }
            }
        }
    }

    return {};
}

QVariant ExecuteModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        switch (section) {
        case Col::ExeTime:
            return tr("Execute Time");
        case Col::CronTime:
            return tr("Time");
        case Col::User:
            return tr("User");
        case Col::Command:
            return tr("Command");
        }
    }

    return {};
}
void ExecuteModel::sort(int column, Qt::SortOrder order)
{
    if (column < Col::ExeTime || column > Col::Command) {
        return;
    }
    emit layoutAboutToBeChanged({}, VerticalSortHint);
    const auto oldIndexes = persistentIndexList();
    sortColumn = column;
    sortOrder = order;
    sortRows();
    if (!oldIndexes.isEmpty()) {
        QHash<Execute *, int> positions;
        for (int row = 0; row < rowCount({}); ++row) {
            positions.insert(executes[row].get(), row);
        }
        QModelIndexList newIndexes;
        for (const auto &old : oldIndexes) {
            newIndexes.append(index(positions.value(getExecute(old)), old.column(), {}));
        }
        changePersistentIndexList(oldIndexes, newIndexes);
    }
    emit layoutChanged({}, VerticalSortHint);
}

void ExecuteModel::replaceRows(std::vector<std::unique_ptr<Execute>> rows)
{
    beginResetModel();
    executes.swap(rows);
    sortRows();
    endResetModel();
}

void ExecuteModel::sortRows()
{
    std::stable_sort(executes.begin(), executes.end(), [this](const auto &a, const auto &b) {
        const Execute &left = sortOrder == Qt::AscendingOrder ? *a : *b;
        const Execute &right = sortOrder == Qt::AscendingOrder ? *b : *a;
        switch (sortColumn) {
        case Col::ExeTime:
            if (left.scheduledAt.isValid() != right.scheduledAt.isValid()) {
                return left.scheduledAt.isValid();
            }
            if (left.scheduledAt.isValid()) {
                return left.scheduledAt < right.scheduledAt;
            }
            return left.exeTime < right.exeTime;
        case Col::CronTime:
            return left.tCommands->getTime() < right.tCommands->getTime();
        case Col::User:
            return left.tCommands->getUser() < right.tCommands->getUser();
        case Col::Command:
            return left.tCommands->getCommand() < right.tCommands->getCommand();
        }
        return false;
    });
}

int ExecuteModel::highlight(const Crontab *table, const TCommand *command)
{
    int selected = 0;
    for (const auto &row : executes) {
        if (row->tCommands == command) {
            row->sel = 2;
            ++selected;
        } else {
            row->sel = table && row->tCommands->getParent() == table ? 1 : 0;
        }
    }
    if (!executes.empty()) {
        emit dataChanged(index(0, 0, {}), index(rowCount({}) - 1, Col::Command, {}),
                         {Qt::ForegroundRole, Qt::BackgroundRole});
    }
    return selected;
}

Execute *ExecuteModel::getExecute(const QModelIndex &idx)
{

    if (idx.isValid()) {
        return static_cast<Execute *>(idx.internalPointer());
    } else {
        return nullptr;
    }
}
