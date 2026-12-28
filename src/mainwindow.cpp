#include "mainwindow.h"
#include "navpage.h"
#include "searchwindow.h"
#include "ui_mainwindow.h"
#include "utils.h"

#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <QFileIconProvider>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QObject>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <QTabWidget>
#include <QTextEdit>

MainWindow::MainWindow(QWidget *parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindow)
{
	ui->setupUi(this);

	visitedPaths.clear();

	for (auto &item : QDir::drives()) {
		qDebug() << item;
		// This clearly shows that QDir::drives() doesn't detect connected MTP Devices
	}

	FSmodel = new QFileSystemModel();
	//	model->setRootPath(QDir::currentPath());
	qDebug() << "setRootPath" << QDir::rootPath();
	FSmodel->setRootPath(QDir::rootPath());

	//	QFileSystemModel *treeViewModel = new QFileSystemModel(FSmodel);
	//	treeViewModel->setFilter(QDir::AllDirs | QDir::Drives);
	ui->treeView->setModel(FSmodel);
	QHeaderView *header = ui->treeView->header();
	for (int i = 1; i < header->count(); ++i) {
		header->hideSection(i);
	}
	ui->treeView->setSelectionMode(QAbstractItemView::SingleSelection);
	ui->treeView->setSelectionBehavior(QAbstractItemView::SelectRows);
	//	QModelIndex index = model->index(QDir::currentPath());
	//	qDebug() << "index" << index;

	ui->treeView->resizeColumnToContents(0);

	connect(ui->treeView, &QTreeView::clicked, this, &MainWindow::on_treeView_activated);

	QSettings settings;
	QStringList bookmarks = settings.value("bookmarks").toStringList();
	if (!settings.contains("bookmarks")) {
		for (auto location : {QStandardPaths::HomeLocation,
		                      QStandardPaths::DesktopLocation,
		                      QStandardPaths::DocumentsLocation,
		                      QStandardPaths::DownloadLocation}) {
			const QString path = QStandardPaths::writableLocation(location);
			if (!path.isEmpty() && QDir(path).exists())
				bookmarks.append(path);
		}
	}
	for (const QString &path : bookmarks)
		add_bookmark(path);

	ui->actionShow_hidden_files->setChecked(settings.value("showHiddenFiles", false).toBool());
	on_actionShow_hidden_files_triggered(ui->actionShow_hidden_files->isChecked());

	if (settings.contains("darkMode")) {
		ui->actionDark_mode->setChecked(settings.value("darkMode").toBool());
		on_actionDark_mode_triggered(ui->actionDark_mode->isChecked());
	} else {
		ui->actionDark_mode->setChecked(palette().color(QPalette::Window).lightness() < 128);
	}

	update_history_buttons();
}

MainWindow::~MainWindow()
{
	delete ui;
}

void MainWindow::on_actionExit_triggered()
{
	// Closing windows (instead of exit()) lets open search windows cancel their background work.
	QApplication::closeAllWindows();
}

int MainWindow::add_page_to_tabpanel(QString dir, const QString &label)
{
	Navpage *newpage = new Navpage(FSmodel, this);
	newpage->change_dir(dir);
	ui->tabWidget->addTab(newpage, label);
	visitedPaths.push_back(dir);
	update_history_buttons();
	return 0;
}

void MainWindow::new_searchwindow()
{
	SearchWindow *finder = new SearchWindow();
	finder->setAttribute(Qt::WA_DeleteOnClose);
	qDebug() << "Search window created";
	finder->show();
	finder->raise();
	finder->activateWindow();
}

bool MainWindow::check_n_change_dir(const QString &path, CDSource source, bool suppress_warning)
{
	QDir *dir = new QDir(path);
	QString message = "This is not a folder.";
	if (dir->exists()) {
		QDir::setCurrent(path);

		if (source != CDSource::Navtree) {
			locate_in_tree(path);
		}
		if (source != CDSource::Navbar) {
			ui->addressBar->setText(dir->absolutePath());
			ui->addressBar->update();
		}
		if (source != CDSource::Tabchange) {
			Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
			if (currentpage != nullptr) {
				currentpage->change_dir(dir->absolutePath());
				ui->tabWidget->setTabText(ui->tabWidget->currentIndex(), dir->dirName());
				ui->tabWidget->update();
			}
		}

		const QString absolutePath = dir->absolutePath();
		if (visitedPaths.isEmpty() || visitedPaths.back() != absolutePath)
			visitedPaths.push_back(absolutePath);
		if (source != CDSource::History)
			forwardPaths.clear();
		update_history_buttons();
		qDebug() << visitedPaths.size();
		delete dir;
		return true;
	} else {
		if (!suppress_warning)
			show_warning(message);
		delete dir;
		return false;
	}
}

void MainWindow::locate_in_tree(const QString &path)
{
	QDir dir(path);
	while (dir.cdUp()) {
		auto index = FSmodel->index(dir.path());
		ui->treeView->expand(index);
	}
	auto index = FSmodel->index(path);
	ui->treeView->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect);
	ui->treeView->update();
}

void MainWindow::on_actionNew_tab_triggered()
{
	add_page_to_tabpanel(QDir::homePath(), "Home");
}

void MainWindow::on_tabWidget_currentChanged([[maybe_unused]] int index)
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	if (currentpage != nullptr) {
		ui->addressBar->setText(currentpage->get_current_dir());
		locate_in_tree(currentpage->get_current_dir());
		QDir::setCurrent(currentpage->get_current_dir());
	}
}

void MainWindow::on_tabWidget_tabCloseRequested(int index)
{
	QWidget *page = ui->tabWidget->widget(index);
	ui->tabWidget->removeTab(index);
	delete page;
}

void MainWindow::on_addressBar_returnPressed()
{
	check_n_change_dir(ui->addressBar->text(), CDSource::Navbar);
}

void MainWindow::on_treeView_activated(const QModelIndex &index)
{
	check_n_change_dir(FSmodel->filePath(index), CDSource::Navtree);
}

void MainWindow::show_warning(const QString &message)
{
	QMessageBox *alert = new QMessageBox();
	alert->setText(message);
	alert->setIcon(QMessageBox::Warning);
	alert->setWindowIcon(windowIcon());
	alert->exec();
	delete alert;
}

void MainWindow::on_backButton_clicked()
{
	if (visitedPaths.size() < 2)
		return;
	forwardPaths.push_back(visitedPaths.takeLast());
	check_n_change_dir(visitedPaths.takeLast(), CDSource::History);
	update_history_buttons();
}

void MainWindow::on_forwardButton_clicked()
{
	if (forwardPaths.isEmpty())
		return;
	check_n_change_dir(forwardPaths.takeLast(), CDSource::History);
	update_history_buttons();
}

void MainWindow::on_upButton_clicked()
{
	QDir dir = QDir::current();
	if (dir.cdUp())
		check_n_change_dir(dir.absolutePath(), CDSource::Navbutton);
}

void MainWindow::on_actionNew_file_triggered()
{
	bool ok;
	QString filename = QInputDialog::getText(this,
	                                         tr("Create a new file"),
	                                         tr("Enter filename:"),
	                                         QLineEdit::Normal,
	                                         tr("New file"),
	                                         &ok);
	if (ok && !filename.isEmpty()) {
		QFile file(filename);
		if (file.open(QIODeviceBase::NewOnly)) {
			qDebug() << "File created successfully";
			file.close();
		} else {
			qDebug() << "Unable to create file";
		}
	}
}

void MainWindow::on_actionNew_folder_triggered()
{
	bool ok;
	QString path = QInputDialog::getText(this,
	                                     tr("Create a new folder"),
	                                     tr("Enter path:"),
	                                     QLineEdit::Normal,
	                                     tr("New folder"),
	                                     &ok);

	if (ok && !path.isEmpty()) {
		QDir dir;
		if (!dir.exists(path)) {
			dir.mkdir(path);
			qDebug() << "Directory created successfully";
		} else {
			qDebug() << "Directory already exists";
		}
	}
}

void MainWindow::on_actionDelete_triggered()
{
	delete_selection(false);
}

void MainWindow::on_actionDelete_permanently_triggered()
{
	delete_selection(true);
}

void MainWindow::delete_selection(bool permanently)
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	if (!currentpage)
		return;
	const QStringList paths_to_delete = currentpage->get_selection();
	if (paths_to_delete.isEmpty())
		return;

	const int count = static_cast<int>(paths_to_delete.size());
	const QString question = permanently
	                             ? tr("Permanently delete %n item(s)? This cannot be undone.", "", count)
	                             : tr("Move %n item(s) to the trash?", "", count);
	if (QMessageBox::warning(this, tr("Confirm delete"), question, QMessageBox::Ok | QMessageBox::Cancel)
	    != QMessageBox::Ok)
		return;

	QStringList failed;
	for (const QString &path : paths_to_delete) {
		bool deleted;
		if (!permanently)
			deleted = QFile::moveToTrash(path);
		else if (QFileInfo(path).isDir())
			deleted = QDir(path).removeRecursively();
		else
			deleted = QFile::remove(path);
		if (!deleted)
			failed.append(QDir::toNativeSeparators(path));
	}

	if (!failed.isEmpty())
		show_warning(tr("Could not delete:\n%1").arg(failed.join('\n')));
	else
		ui->statusbar->showMessage(permanently ? tr("Deleted %n item(s)", "", count)
		                                       : tr("Moved %n item(s) to the trash", "", count),
		                           3000);
}

void MainWindow::on_actionRename_triggered()
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	if (currentpage) {
		QStringList selectedItems = currentpage->get_selection();
		foreach (QString selectedItem, selectedItems) {
			if (!selectedItem.isEmpty()) {
				bool ok;
				QFileInfo fileInfo(selectedItem);
				QString newName = QInputDialog::getText(this,
				                                        tr("Rename"),
				                                        tr("New name:"),
				                                        QLineEdit::Normal,
				                                        fileInfo.completeBaseName(),
				                                        &ok);
				if (ok && !newName.isEmpty()) {
					QFile item(selectedItem);
					QString itemType = fileInfo.isDir() ? "Folder" : "File";
					if (item.rename(newName)) {
						qDebug() << itemType << " renamed successfully";
					} else {
						qDebug() << "Error renaming " << itemType;
					}
				}
			}
		}
	}
}

void MainWindow::on_actionCut_triggered()
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	if (currentpage) {
		itemsToCopy.clear();
		itemsToMove = currentpage->get_selection();
		qDebug() << "Cut successfully";
	}
}

void MainWindow::on_actionCopy_triggered()
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	if (currentpage) {
		itemsToMove.clear();
		itemsToCopy = currentpage->get_selection();
		qDebug() << "Copied successfully";
	}
}

void MainWindow::on_actionPaste_triggered()
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	if (currentpage) {
		foreach (QString path, itemsToCopy) {
			QFileInfo item(path);
			qDebug() << "Name:" << item.fileName();
			qDebug() << "path: " << path;
			if (item.isFile()) {
				QString newPath = QDir::current().absoluteFilePath(item.fileName());
				qDebug() << "new path:" << newPath;
				qDebug() << "Copy result" << QFile::copy(path, newPath);
			} else {
				copyOrMoveDirectorySubtree(path, QDir::currentPath(), false, false);
			}
		}
		foreach (QString path, itemsToMove) {
			QFileInfo item(path);
			qDebug() << "Name:" << item.fileName();
			qDebug() << "path: " << path;
			if (item.isFile()) {
				QString newPath = QDir::current().absoluteFilePath(item.fileName());
				qDebug() << "new path:" << newPath;
				qDebug() << "Copy result" << QFile::copy(path, newPath);
				qDebug() << "Remove result" << QFile::remove(path);
			} else {
				copyOrMoveDirectorySubtree(path, QDir::currentPath(), true, false);
			}
		}
	}
}

void MainWindow::on_actionClose_tab_triggered()
{
	Navpage *currentpage = static_cast<Navpage *>(ui->tabWidget->currentWidget());
	int current_index = ui->tabWidget->currentIndex();
	ui->tabWidget->removeTab(current_index);
	delete currentpage;
}

void MainWindow::on_searchButton_clicked()
{
	new_searchwindow();
}

void MainWindow::update_history_buttons()
{
	ui->backButton->setEnabled(visitedPaths.size() > 1);
	ui->forwardButton->setEnabled(!forwardPaths.isEmpty());
}

void MainWindow::add_bookmark(const QString &path)
{
	const QString absolutePath = QDir(path).absolutePath();
	for (int i = 0; i < ui->bookmarksList->count(); ++i) {
		if (ui->bookmarksList->item(i)->data(Qt::UserRole).toString() == absolutePath)
			return;
	}

	const QDir dir(absolutePath);
	QString label = dir.dirName();
	if (absolutePath == QDir::homePath())
		label = tr("Home");
	else if (dir.isRoot())
		label = QDir::toNativeSeparators(absolutePath);

	auto *item = new QListWidgetItem(QFileIconProvider().icon(QFileInfo(absolutePath)),
	                                 label,
	                                 ui->bookmarksList);
	item->setData(Qt::UserRole, absolutePath);
	item->setToolTip(QDir::toNativeSeparators(absolutePath));
}

void MainWindow::save_bookmarks()
{
	QStringList paths;
	for (int i = 0; i < ui->bookmarksList->count(); ++i)
		paths.append(ui->bookmarksList->item(i)->data(Qt::UserRole).toString());
	QSettings().setValue("bookmarks", paths);
}

void MainWindow::on_actionAdd_bookmark_triggered()
{
	add_bookmark(QDir::currentPath());
	save_bookmarks();
	ui->statusbar->showMessage(tr("Bookmarked %1").arg(QDir::toNativeSeparators(QDir::currentPath())),
	                           3000);
}

void MainWindow::on_bookmarksList_itemClicked(QListWidgetItem *item)
{
	check_n_change_dir(item->data(Qt::UserRole).toString(), CDSource::Navbutton);
}

void MainWindow::on_bookmarksList_customContextMenuRequested(const QPoint &pos)
{
	QListWidgetItem *item = ui->bookmarksList->itemAt(pos);
	if (!item)
		return;

	QMenu menu(this);
	QAction *removeAction = menu.addAction(tr("Remove bookmark"));
	if (menu.exec(ui->bookmarksList->viewport()->mapToGlobal(pos)) == removeAction) {
		delete item;
		save_bookmarks();
	}
}

void MainWindow::on_actionShow_hidden_files_triggered(bool checked)
{
	QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs;
	if (checked)
		filters |= QDir::Hidden;
	FSmodel->setFilter(filters);
	QSettings().setValue("showHiddenFiles", checked);
}

void MainWindow::on_actionDark_mode_triggered(bool checked)
{
	QPalette theme = QApplication::style()->standardPalette();
	if (checked) {
		const QColor window(45, 45, 48);
		const QColor disabled(127, 127, 127);
		theme.setColor(QPalette::Window, window);
		theme.setColor(QPalette::WindowText, Qt::white);
		theme.setColor(QPalette::Base, QColor(30, 30, 30));
		theme.setColor(QPalette::AlternateBase, window);
		theme.setColor(QPalette::ToolTipBase, window);
		theme.setColor(QPalette::ToolTipText, Qt::white);
		theme.setColor(QPalette::PlaceholderText, disabled);
		theme.setColor(QPalette::Text, Qt::white);
		theme.setColor(QPalette::Button, window);
		theme.setColor(QPalette::ButtonText, Qt::white);
		theme.setColor(QPalette::Link, QColor(86, 156, 214));
		theme.setColor(QPalette::Highlight, QColor(38, 79, 120));
		theme.setColor(QPalette::HighlightedText, Qt::white);
		theme.setColor(QPalette::Disabled, QPalette::Text, disabled);
		theme.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
		theme.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
	}
	QApplication::setPalette(theme);
	QSettings().setValue("darkMode", checked);
}
