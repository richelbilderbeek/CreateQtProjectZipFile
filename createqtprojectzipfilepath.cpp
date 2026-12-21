#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Weffc++"
#pragma GCC diagnostic ignored "-Wunused-local-typedefs"
#include "createqtprojectzipfilepath.h"
#include <boost/algorithm/string/classification.hpp>
#include <boost/algorithm/string/split.hpp>

#include <QDir>
#include <QFile>

#include "fileio.h"
#pragma GCC diagnostic pop

namespace {

///Split a path into its folders and filename
std::vector<std::string> SplitPath(const std::string& filename)
{
  std::vector<std::string> v;
  boost::algorithm::split(v, filename, boost::algorithm::is_any_of(ribi::fileio::FileIo().GetPathSeperator()), boost::algorithm::token_compress_on);
  return v;
}

} //~namespace

ribi::CreateQtProjectZipFile::Path::Path(const std::string& s)
  : m_filename(ExtractFilename(s)),
    m_main_folder(ExtractMainFolder(s)),
    m_sub_folder(ExtractSubFolder(s))
{

}

ribi::CreateQtProjectZipFile::Path::Path(const std::string& main_folder,const std::string& sub_folder, const std::string& filename)
  : m_filename(filename),
    m_main_folder(main_folder),
    m_sub_folder(sub_folder)
{

}

std::string ribi::CreateQtProjectZipFile::Path::ExtractFilename(const std::string& filename)
{
  const std::vector<std::string> v = SplitPath(filename);
  //Splitting always results in at least one element
  assert(!v.empty());
  return v.back();
}

std::string ribi::CreateQtProjectZipFile::Path::ExtractMainFolder(const std::string& filename)
{
  const std::vector<std::string> v = SplitPath(filename);
  std::string t = (v.size() >= 3 ? v[ v.size() - 3] : std::string());
  assert(t!="r");
  if (t=="..") t = std::string();
  if (t=="fparser4.5.1") return "Libraries" + fileio::FileIo().GetPathSeperator() +"fparser4.5.1";
  return t;
}

std::string ribi::CreateQtProjectZipFile::Path::ExtractSubFolder(const std::string& filename)
{
  const std::vector<std::string> v = SplitPath(filename);
  std::string t = (v.size() >= 2 ? v[ v.size() - 2] : std::string());
  assert(t!="r");
  if (t=="..") t = std::string();
  return t;
}

bool ribi::CreateQtProjectZipFile::Path::IsComplete() const
{
  return !m_main_folder.empty()
      && !m_sub_folder.empty()
      && !m_filename.empty();
}

bool ribi::CreateQtProjectZipFile::Path::IsPresent() const
{
  const std::string path
    = ".."
    + ribi::fileio::FileIo().GetPathSeperator()
    + ".."
    + ribi::fileio::FileIo().GetPathSeperator()
    + ToStr();
  //TRACE(path);
  return ribi::fileio::FileIo().IsRegularFile(path);
}

void ribi::CreateQtProjectZipFile::Path::SetMainFolder(const std::string& s)
{
  m_main_folder = s;
}

void ribi::CreateQtProjectZipFile::Path::SetSubFolder(const std::string& s)
{
  m_sub_folder = s;
}

std::string ribi::CreateQtProjectZipFile::Path::ToStr() const
{
  return m_main_folder + fileio::FileIo().GetPathSeperator() + m_sub_folder + fileio::FileIo().GetPathSeperator() + m_filename;
}
