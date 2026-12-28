#include "searchwindow.h"
#include "ui_searchwindow.h"

#include <QDirIterator>
#include <QHeaderView>
#include <QPromise>
#include <QPushButton>
#include <QRegularExpression>
#include <QtConcurrent>

namespace {

// Runs on a worker thread; checks for cancellation so the Stop button and closing the window work.
void find_matches(QPromise<QList<QFileInfo>> &promise,
                  const QString &searchPath,
                  QDir::Filters filters,
                  const QRegularExpression &matcher)
{
	QList<QFileInfo> found;
	QDirIterator diritems(searchPath, filters, QDirIterator::Subdirectories);
	while (diritems.hasNext()) {
		if (promise.isCanceled())
			return;
		const QFileInfo fileInfo = diritems.nextFileInfo();
		if (matcher.match(fileInfo.fileName()).hasMatch())
			found.append(fileInfo);
	}
	promise.addResult(found);
}

} // namespace

SearchWindow::SearchWindow(QWidget *parent)
	: QMainWindow(parent)
	, ui(new Ui::SearchWindow)
{
	ui->setupUi(this);

	ui->search_path->setText(QDir::currentPath());

	model = new QFileInfoListModel();
	ui->resultView->setModel(model);

	connect(ui->searchButton, &QPushButton::clicked, this, &SearchWindow::search);
	connect(&watcher, &QFutureWatcher<QList<QFileInfo>>::finished, this, &SearchWindow::show_results);
}

SearchWindow::~SearchWindow()
{
	watcher.cancel();
	delete ui;
	delete model;
}

void SearchWindow::search()
{
	if (watcher.isRunning()) {
		watcher.cancel();
		return;
	}

	const QString key = ui->search_key->text();
	const QString searchpath = ui->search_path->text();
	const QString pattern = ui->useWildcards->isChecked()
	                            ? QRegularExpression::wildcardToRegularExpression(key)
	                            : QRegularExpression::escape(key);
	const QRegularExpression matcher(pattern,
	                                 ui->caseSensitive->isChecked()
	                                     ? QRegularExpression::NoPatternOption
	                                     : QRegularExpression::CaseInsensitiveOption);

	QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;

	if (ui->searchHidden->isChecked())
		filters |= QDir::Hidden;
	if (ui->searchSystem->isChecked())
		filters |= QDir::System;

	ui->searchButton->setText(tr("Stop"));
	statusBar()->showMessage(tr("Searching..."));
	watcher.setFuture(QtConcurrent::run(find_matches, searchpath, filters, matcher));
}

void SearchWindow::show_results()
{
	ui->searchButton->setText(tr("Search"));
	if (watcher.isCanceled() || watcher.future().resultCount() == 0) {
		statusBar()->showMessage(tr("Search stopped"));
		return;
	}

	results = watcher.result();
	model->setQFileInfoList(results);
	ui->resultView->resizeColumnsToContents();
	statusBar()->showMessage(tr("%n item(s) found", "", static_cast<int>(results.size())));
}
