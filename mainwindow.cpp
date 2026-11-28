#include "mainwindow.h"
#include "aboutdialog.h"
#include "ui_mainwindow.h"
#include <QFile>
#include <QMessageBox>
#include <QGuiApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QDir>
#include <QElapsedTimer>
#include "descompacter.hpp"

#include <QGraphicsTextItem>
#include <QPainter>
#include <QImage>
#include "compacter.hpp"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(scene);
    ui->graphicsView->setRenderHint(QPainter::Antialiasing);
    ui->graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
    ui->graphicsView->setBackgroundBrush(Qt::white);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_pushButton_clicked()
{
    QFile file(ui->lineEdit->text());
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Erro",
                             "Não foi possível abrir o arquivo:\n" + file.fileName());
        return;
    }

    wchar_t input_char;
    std::wstring input_string;

    QString text = QString::fromUtf8(file.readAll());

    if (text.isEmpty()) {
        QMessageBox::warning(this, "Erro", "O arquivo está vazio.");
        return;
    }
    statusBar()->showMessage(QString("Compactação iniciada, aguarde!"));
    QCoreApplication::processEvents();

    huffman = std::make_unique<HT::huffman>(text.toStdWString());
    // ui->tabWidget->setCurrentIndex(1);

    ui->plainTextEdit->setPlainText(text);
    ui->plainTextEdit->setReadOnly(true);
    fill_table();
    fill_stats(file.size());
    fill_bits();
    fill_tree();
    statusBar()->showMessage(QString("Compactação concluída!"));
}

void MainWindow::fill_table()
{
    if (!huffman) return;

    const auto freqs = huffman->get_char_frequencies();
    const auto codes = huffman->get_huffman_codes();

    ui->tableWidget->setSortingEnabled(false);
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(static_cast<int>(freqs.size()));

    int row = 0;
    for (const auto &[ch, freq] : freqs) {
        // Torna visíveis os caracteres invisíveis
        QString chText;
        switch (ch) {
        case L' ':
            chText = "␣ (espaço)";
            break;
        case L'\n':
            chText = "\\n";
            break;
        case L'\t':
            chText = "\\t";
            break;
        case L'\r':
            chText = "\\r";
            break;
        default:
            chText = QString::fromWCharArray(&ch, 1);
        }

        auto it = codes.find(ch);
        QString code =
            (it != codes.end()) ? QString::fromStdWString(it->second) : "";
        int bits = code.length();

        // Números via setData para a ordenação ser numérica, não alfabética
        auto *itemFreq = new QTableWidgetItem;
        itemFreq->setData(Qt::DisplayRole, freq);
        auto *itemBits = new QTableWidgetItem;
        itemBits->setData(Qt::DisplayRole, bits);
        auto *itemTotal = new QTableWidgetItem;
        itemTotal->setData(Qt::DisplayRole, freq * bits);

        ui->tableWidget->setItem(row, 0, new QTableWidgetItem(chText));
        ui->tableWidget->setItem(row, 1, itemFreq);
        ui->tableWidget->setItem(row, 2, new QTableWidgetItem(code));
        ui->tableWidget->setItem(row, 3, itemBits);
        ui->tableWidget->setItem(row, 4, itemTotal);
        ++row;
    }

    ui->tableWidget->setSortingEnabled(true);
    ui->tableWidget->sortItems(1, Qt::DescendingOrder);   // mais frequentes primeiro
    // ui->tableWidget->resizeColumnsToContents();
}

void MainWindow::fill_stats(qint64 originalBytes)
{
    const auto freqs = huffman->get_char_frequencies();
    const auto codes = huffman->get_huffman_codes();

    // Total de bits comprimidos = soma de (frequência × tamanho do código)
    qint64 compressedBits = 0;
    for (const auto &[ch, freq] : freqs) {
        auto it = codes.find(ch);
        if (it != codes.end())
            compressedBits += static_cast<qint64>(freq) * it->second.size();
    }

    const qint64 originalBits    = originalBytes * 8;
    const qint64 compressedBytes = (compressedBits + 7) / 8;   // arredonda para cima
    const qint64 diffBytes       = originalBytes - compressedBytes;
    const double ratio = originalBytes > 0 ? 100.0 * diffBytes / originalBytes : 0.0;

    QLocale loc;   // formata com separador de milhar (1.234.567)
    ui->label_2->setText(QString("%1 bytes (%2 bits)")
                             .arg(loc.toString(originalBytes), loc.toString(originalBits)));
    ui->label_4->setText(QString("%1 bytes (%2 bits)")
                             .arg(loc.toString(compressedBytes), loc.toString(compressedBits)));
    ui->label_6->setText(QString("%1 bytes economizados (%2%)")
                             .arg(loc.toString(diffBytes))
                             .arg(ratio, 0, 'f', 2));
}

void MainWindow::fill_bits()
{
    encodedBits = QString::fromStdWString(huffman->get_encoded_text());

    constexpr qsizetype MAX_PREVIEW = 100'000;   // bits mostrados na tela
    const qsizetype n = qMin(encodedBits.size(), MAX_PREVIEW);

    // Formata: grupos de 8 bits separados por espaço, 8 grupos por linha
    QString preview;
    preview.reserve(n + n / 8 + 1);
    for (qsizetype i = 0; i < n; ++i) {
        preview += encodedBits[i];
        if ((i + 1) % 64 == 0)      preview += '\n';
        else if ((i + 1) % 8 == 0)  preview += ' ';
    }

    if (encodedBits.size() > MAX_PREVIEW)
        preview += QString("\n\n... (mostrando %1 de %2 bits — use \"Copiar\" para obter tudo)")
                       .arg(QLocale().toString(n), QLocale().toString(encodedBits.size()));

    ui->plainTextEdit_2->setReadOnly(true);
    ui->plainTextEdit_2->setPlainText(preview);
}


void MainWindow::on_pushButton_copy_clicked()
{
    if (encodedBits.isEmpty()) return;
    QGuiApplication::clipboard()->setText(encodedBits);
    QMessageBox::information(this, "Copiado",
                             QString("%1 bits copiados.").arg(QLocale().toString(encodedBits.size())));
}


void MainWindow::on_pushButtonopen_clicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Abrir arquivo de texto",
        QDir::homePath(),
        "Arquivos de texto (*.txt);;Todos os arquivos (*)");

    if (path.isEmpty()) return;   // usuário cancelou

    ui->lineEdit->setText(path);
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        ui->plainTextEdit->setPlainText(QString::fromUtf8(file.readAll()));
        ui->plainTextEdit->setReadOnly(true);
    }
}


void MainWindow::on_pushButton_openComp_clicked()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Abrir arquivo compactado", QDir::homePath(),
        "Arquivo compactado (*.tar);;Todos os arquivos (*)");
    if (!path.isEmpty())
        ui->lineEdit_compPath->setText(path);
}


void MainWindow::on_pushButton_descomp_clicked()
{
    const QString inPath = ui->lineEdit_compPath->text();
    if (!QFileInfo::exists(inPath)) {
        QMessageBox::warning(this, "Erro", "Selecione um arquivo .tar válido.");
        return;
    }

    const QString outPath = QFileDialog::getSaveFileName(
        this, "Salvar texto descompactado",
        QFileInfo(inPath).absolutePath() + "/arq_descompactado.txt",
        "Texto (*.txt)");
    if (outPath.isEmpty()) return;

    QApplication::setOverrideCursor(Qt::WaitCursor);
    QElapsedTimer timer;
    timer.start();
    statusBar()->showMessage(QString("Descompactação iniciada, aguarde!"));
    QCoreApplication::processEvents();

    HT::descompacter d;
    const int status = d.descompactar(inPath.toStdString(), outPath.toStdString());

    const qint64 ms = timer.elapsed();
    QApplication::restoreOverrideCursor();

    switch (status) {
    case 1: QMessageBox::critical(this, "Erro", "Falha ao ler a tabela de códigos (codificacao.txt)."); return;
    case 2: QMessageBox::critical(this, "Erro", "Falha ao ler os dados compactados (arq_compactado.txt)."); return;
    case 3: QMessageBox::critical(this, "Erro", "Não foi possível extrair o .tar."); return;
    }

    // Mostra o resultado
    QFile out(outPath);
    if (!out.open(QIODevice::ReadOnly)) return;
    const QByteArray data = out.readAll();

    ui->plainTextEdit_descomp->setPlainText(QString::fromUtf8(data.left(20 * 1024)));

    QLocale loc;
    const qint64 inSize = QFileInfo(inPath).size();
    ui->label_descompInfo->setText(
        QString("Compactado: %1  →  Descompactado: %2  |  Tempo: %3 ms")
            .arg(loc.formattedDataSize(inSize), loc.formattedDataSize(data.size()))
            .arg(ms));

    statusBar()->showMessage("Descompactado em " + outPath, 5000);
}


void MainWindow::on_pushButton_zoomOut_clicked()
{
    ui->graphicsView->scale(0.8, 0.8);
}


void MainWindow::on_pushButton_zoomReset_clicked()
{
     ui->graphicsView->resetTransform();
}


void MainWindow::on_pushButton_zoomIn_clicked()
{
    ui->graphicsView->scale(1.25, 1.25);
}


void MainWindow::on_pushButton_export_clicked()
{
    if (scene->items().isEmpty()) return;
    const QString path = QFileDialog::getSaveFileName(
        this, "Exportar árvore", QDir::homePath() + "/arvore.png", "Imagem PNG (*.png)");
    if (path.isEmpty()) return;

    const QRectF rect = scene->sceneRect();
    QImage img(rect.size().toSize() * 2, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    scene->render(&p, QRectF(img.rect()), rect);
    p.end();

    if (!img.save(path))
        QMessageBox::warning(this, "Erro", "Não foi possível salvar a imagem.");
}


static QString char_label(wchar_t ch)
{
    switch (ch) {
    case L' ':  return "␣";
    case L'\n': return "\\n";
    case L'\t': return "\\t";
    case L'\r': return "\\r";
    default:    return QString::fromWCharArray(&ch, 1);
    }
}

qreal MainWindow::layout_node(const HT::node *n, int depth, const QString &code, int &leafCounter)
{
    constexpr qreal DX = 50;   // distância horizontal entre folhas
    constexpr qreal DY = 70;   // distância vertical entre níveis
    constexpr qreal R  = 18;   // "raio" do nó

    const qreal y = depth * DY;
    const bool leaf = !n->get_leftnode() && !n->get_rightnode();
    qreal x;

    if (leaf) {
        // folhas ganham colunas em sequência: 0, 50, 100...
        x = leafCounter++ * DX;
    } else {
        // primeiro desenha os filhos, depois fica no meio deles
        const qreal xl = layout_node(n->get_leftnode(),  depth + 1, code + "0", leafCounter);
        const qreal xr = layout_node(n->get_rightnode(), depth + 1, code + "1", leafCounter);
        x = (xl + xr) / 2;

        const qreal yc = y + DY;
        scene->addLine(x, y, xl, yc, QPen(Qt::gray))->setZValue(-1);  // atrás dos nós
        scene->addLine(x, y, xr, yc, QPen(Qt::gray))->setZValue(-1);
        auto *t0 = scene->addText("0");
        t0->setDefaultTextColor(Qt::black);
        t0->setPos((x + xl) / 2 - 16, (y + yc) / 2 - 14);


        auto *t1 = scene->addText("1");
        t1->setDefaultTextColor(Qt::black);
        t1->setPos((x + xr) / 2 + 4,  (y + yc) / 2 - 14);
    }

    QGraphicsItem *shape;
    QString label;
    if (leaf) {
        shape = scene->addRect(x - R, y - R, 2 * R, 2.4 * R,
                               QPen(Qt::black), QBrush(QColor("#cde4ff")));
        label = char_label(n->get_character()) + "\n" + QString::number(n->get_frequency());
        shape->setToolTip(QString("'%1'  freq: %2  código: %3")
                              .arg(char_label(n->get_character()))
                              .arg(n->get_frequency())
                              .arg(code));
    } else {
        shape = scene->addEllipse(x - R, y - R, 2 * R, 2 * R,
                                  QPen(Qt::black), QBrush(Qt::white));
        label = QString::number(n->get_frequency());
    }

    auto *text = scene->addText(label);
    text->setDefaultTextColor(Qt::black);
    QFont f = text->font(); f.setPointSize(8); text->setFont(f);
    const QRectF br = text->boundingRect();
    text->setPos(x - br.width() / 2, (leaf ? y + 0.2 * R : y) - br.height() / 2);  // centraliza
    text->setAcceptHoverEvents(false);   // tooltip continua vindo do retângulo

    return x;
}

void MainWindow::fill_tree()
{
    scene->clear();
    const HT::node *root = huffman->get_root();
    if (!root) return;

    int leafCounter = 0;
    layout_node(root, 0, "", leafCounter);

    scene->setSceneRect(scene->itemsBoundingRect().adjusted(-20, -20, 20, 20));
    ui->graphicsView->resetTransform();
}

void MainWindow::on_pushButton_save_clicked()
{
    if (!huffman) {
        QMessageBox::warning(this, "Erro", "Clique em \"Compactar\" antes de salvar.");
        return;
    }

    const QString path = QFileDialog::getSaveFileName(
        this, "Salvar arquivo compactado",
        QDir::homePath() + "/arq_zipado.tar",
        "Arquivo compactado (*.tar)");
    if (path.isEmpty()) return;   // usuário cancelou

    QApplication::setOverrideCursor(Qt::WaitCursor);
    HT::compacter c(huffman->get_encoded_text(), *huffman);
    const int status = c.compactador(path.toStdString());
    QApplication::restoreOverrideCursor();

    switch (status) {
    case 1: QMessageBox::critical(this, "Erro", "Falha ao gravar os dados compactados."); return;
    case 2: QMessageBox::critical(this, "Erro", "Falha ao gravar a tabela de códigos."); return;
    case 3: QMessageBox::critical(this, "Erro", "Não foi possível criar o .tar."); return;
    }

    ui->lineEdit_compPath->setText(path);   // já deixa pronto na aba Descompactar
    statusBar()->showMessage("Salvo em " + path, 5000);
}


void MainWindow::on_action_Sobre_triggered()
{
    AboutDialog dialog(this);
    dialog.exec();
}

