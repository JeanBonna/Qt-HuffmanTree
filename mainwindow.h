#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "huffman.hpp"
#include <QGraphicsScene>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    std::unique_ptr<HT::huffman> huffman;

private slots:
    void on_pushButton_clicked();

    void on_pushButton_copy_clicked();

    void on_pushButtonopen_clicked();

    void on_pushButton_openComp_clicked();

    void on_pushButton_descomp_clicked();

    void on_pushButton_zoomOut_clicked();

    void on_pushButton_zoomReset_clicked();

    void on_pushButton_zoomIn_clicked();

    void on_pushButton_export_clicked();

    void on_pushButton_save_clicked();

    void on_action_Sobre_triggered();

private:
    Ui::MainWindow *ui;
    void fill_table();
    void fill_stats(qint64 originalBytes);
    void fill_bits();
    QString encodedBits;

    QGraphicsScene *scene;
    void fill_tree();
    qreal layout_node(const HT::node *n, int depth, const QString &code, int &leafCounter);
};
#endif // MAINWINDOW_H
