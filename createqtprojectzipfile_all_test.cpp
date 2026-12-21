// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QDir>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>

#include "createqtprojectzipfilemaindialog.h"
#include "createqtprojectzipfilemenudialog.h"
#include "createqtprojectzipfilepath.h"
#include "qtcreateqtprojectzipfilemaindialog.h"
#include "qtcreateqtprojectzipfilemenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

const std::string project_folder = "createqtprojectzipfile_test_project";

/// Create a small Qt Creator project to create a script for
void create_project()
{
  QDir().mkpath(project_folder.c_str());
  std::ofstream(project_folder + "/test.pro") << "SOURCES += main.cpp\nHEADERS += main.h\n";
  std::ofstream(project_folder + "/main.cpp") << "int main() {}\n";
  std::ofstream(project_folder + "/main.h") << "\n";
}

/// The project folder, as seen from two folders up, e.g. 'work/CreateQtProjectZipFile/test_project'
std::string get_this_folder_from_two_folders_up()
{
  const QDir here = QDir::current();
  QDir parent = here;
  parent.cdUp();
  return (parent.dirName() + "/" + here.dirName()).toStdString() + "/" + project_folder;
}

void test_path()
{
  using ribi::CreateQtProjectZipFile::Path;
  Path p("Classes/CppAbout/about.cpp");
  check(p.GetMainFolder() == "Classes", "GetMainFolder");
  check(p.GetSubFolder() == "CppAbout", "GetSubFolder");
  check(p.GetFilename() == "about.cpp", "GetFilename");
  check(p.IsComplete(), "IsComplete");
  check(!p.IsPresent(), "IsPresent");
  check(p.ToStr() == "Classes/CppAbout/about.cpp", "ToStr");
  p.SetMainFolder("Tools");
  p.SetSubFolder("Tool");
  check(p.ToStr() == "Tools/Tool/about.cpp", "SetMainFolder and SetSubFolder");
  check(!Path("about.cpp").IsComplete(), "A filename only is incomplete");
  check(Path("../../about.cpp").GetMainFolder().empty(), "Two folders up is not a main folder");
  check(Path("../x/about.cpp").GetSubFolder() == "x", "A sub folder");
  check(Path("../../about.cpp").GetSubFolder().empty(), "One folder up is not a sub folder");
  check(Path("fparser4.5.1/x/a.cpp").GetMainFolder() == "Libraries/fparser4.5.1", "fparser is in the Libraries folder");
  check(Path::ExtractFilename("").empty(), "An empty path has no filename");
  const Path q("A", "B", "c.cpp");
  check(q.ToStr() == "A/B/c.cpp", "Construct from parts");
}

void test_main_dialog()
{
  const ribi::CreateQtProjectZipFileMainDialog d("../../" + get_this_folder_from_two_folders_up());
  check(!d.GetScript().empty(), "Create a script");
}

void test_menu_dialog()
{
  ribi::CreateQtProjectZipFile::MenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"CreateQtProjectZipFile", arg} ) == 0, "Command-line argument " + arg);
  }
  const std::string folder = "../../" + get_this_folder_from_two_folders_up();
  check(d.Execute( {"CreateQtProjectZipFile"} ) == 0, "Without arguments, show the help");
  check(d.Execute( {"CreateQtProjectZipFile", "-f", "absent"} ) == 1, "Absent folder");
  check(d.Execute( {"CreateQtProjectZipFile", "-f", "absent", "-s"} ) == 1, "Absent folder, silently");
  check(d.Execute( {"CreateQtProjectZipFile", "-f", "."} ) == 1, "A folder that does not start with ../../");
  check(d.Execute( {"CreateQtProjectZipFile", "-f", ".", "--silent"} ) == 1, "A folder that does not start with ../../, silently");
  check(d.Execute( {"CreateQtProjectZipFile", "--folder", folder} ) == 0, "Create a script");
  check(d.Execute( {"CreateQtProjectZipFile", "-f", folder, "-s"} ) == 0, "Create a script, silently");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(200);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  ribi::QtCreateQtProjectZipFileMainDialog d;
  d.show();
  QLineEdit * const edit = d.findChild<QLineEdit*>();
  QPlainTextEdit * const text = d.findChild<QPlainTextEdit*>();
  edit->setText("absent");
  check(text->toPlainText().contains("does not exist"), "An absent folder");
  edit->setText(get_this_folder_from_two_folders_up().c_str());
  check(!text->toPlainText().contains("does not exist"), "Create a script");
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the dialog");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the dialog");
}

void test_qt_menu_dialog()
{
  ribi::QtCreateQtProjectZipFileMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  QApplication app(argc, argv);
  create_project();
  test_path();
  test_main_dialog();
  test_menu_dialog();
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  QDir(project_folder.c_str()).removeRecursively();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
