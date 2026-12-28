#include "mainwindow.h"

#include <QApplication>
#include <QDir>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
	QApplication a(argc, argv);
	QApplication::setOrganizationName("FileDeck");
	QApplication::setApplicationName("FileDeck");
	QDir::setCurrent(QDir::homePath());
	// Fusion on every platform so the light and dark palettes render consistently.
	QApplication::setStyle(QStyleFactory::create("Fusion"));
	MainWindow w;
	w.add_page_to_tabpanel(QDir::homePath(), "Home");
	qDebug() << "Home" << QDir::homePath();
	w.showMaximized(); // Maximize on launch
	return a.exec();
}
