#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QFileSystemModel>
#include <QList>
#include <QListWidgetItem>
#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui
{
	class MainWindow;
}
QT_END_NAMESPACE

/*!
 * \brief The MainWindow class is responsible for the primary application window.
*/
class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	MainWindow(QWidget *parent = nullptr);
	~MainWindow();

	int add_page_to_tabpanel(QString dir, const QString &label);

	enum class CDSource { Navbar, Navpage, Navtree, Navbutton, Tabchange, History };

private slots:
	void on_actionExit_triggered();

	void on_actionNew_tab_triggered();

	void on_tabWidget_currentChanged(int index);

	void on_tabWidget_tabCloseRequested(int index);

	void on_addressBar_returnPressed();

	void on_treeView_activated(const QModelIndex &index);

	void on_backButton_clicked();

	void on_upButton_clicked();

	void on_actionNew_file_triggered();

	void on_actionNew_folder_triggered();

	void on_actionDelete_triggered();

	void on_actionRename_triggered();

	void on_actionCopy_triggered();

	void on_actionPaste_triggered();

	void on_actionCut_triggered();

	void on_actionClose_tab_triggered();

	void on_searchButton_clicked();

	void on_forwardButton_clicked();

	void on_actionDelete_permanently_triggered();

	void on_actionAdd_bookmark_triggered();

	void on_actionShow_hidden_files_triggered(bool checked);

	void on_actionDark_mode_triggered(bool checked);

	void on_bookmarksList_itemClicked(QListWidgetItem *item);

	void on_bookmarksList_customContextMenuRequested(const QPoint &pos);

private:
	Ui::MainWindow *ui;
	QList<QString> visitedPaths;
	QList<QString> forwardPaths;
	QFileSystemModel *FSmodel = new QFileSystemModel();
	QStringList itemsToCopy, itemsToMove;

	bool check_n_change_dir(const QString &path, CDSource source, bool suppress_warning = false);
	void new_searchwindow();
	void locate_in_tree(const QString &path);
	void show_warning(const QString &message);
	void update_history_buttons();
	void delete_selection(bool permanently);
	void add_bookmark(const QString &path);
	void save_bookmarks();

	friend class Navpage;
};
#endif // MAINWINDOW_H
