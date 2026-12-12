/***********************************************************
* OMugs - Online Multi-User Game Server                    *
* File:   WhoIsOnline.cpp                                  *
* Usage:  Read Player files and create statswho.xml        *
* Author: Steve Bryant                                     *
************************************************************/

/***********************************************************
* Includes                                                 *
************************************************************/

#include "WhoIsOnline.h"

/***********************************************************
* WhoIsOnline constructor                                  *
************************************************************/

WhoIsOnline::WhoIsOnline(string HomeDir1)
{
  HomeDir = HomeDir1;
  GetPlayers(HomeDir);
}

/***********************************************************
* WhoIsOnline destructor                                   *
************************************************************/

WhoIsOnline::~WhoIsOnline()
{
}

/***********************************************************
 * Close StatsWho file                                     *
 ***********************************************************/

void WhoIsOnline::CloseStatsWho()
{
  // Write last line of xml
  Stuff  = "</webstats>";
  Stuff += "\n";
  StatsWhoFile << Stuff;
  StatsWhoFile.close();
  error_code Error;
  if (!StatsWhoFile)
  {
    filesystem::remove(StatsWhoTempFileName, Error);
    FatalError("WhoIsOnline::CloseStatsWho - Write StatsWho file failed");
    return;
  }
  // The game loop is the sole writer. Publish a complete document on Linux.
  filesystem::rename(StatsWhoTempFileName, StatsWhoFileName, Error);
  if (Error)
  {
    filesystem::remove(StatsWhoTempFileName, Error);
    FatalError("WhoIsOnline::CloseStatsWho - Publish StatsWho file failed");
  }
}

/***********************************************************
 * Open StatsWho file                                      *
 ***********************************************************/

void WhoIsOnline::OpenStatsWho()
{
  StatsWhoFileName  = WEB_SITE_DIR;
  StatsWhoFileName += "StatsWho.xml";
  StatsWhoTempFileName = StatsWhoFileName + ".tmp";
  StatsWhoFile.open(StatsWhoTempFileName);
  if (!StatsWhoFile.is_open())
  { // Create file failed
    FatalError("WhoIsOnline::OpenStatsWho - Create StatsWho file failed");
  }
  // Write first line of xml
  Stuff = "<webstats>";
  Stuff += "\n";
  StatsWhoFile << Stuff;
}

/***********************************************************
 * Get players                                             *
 ***********************************************************/

void WhoIsOnline::GetPlayers(string HomeDir1)
{
  HomeDir = HomeDir1;
  OpenStatsWho();
  for (const auto &entry : filesystem::directory_iterator(PLAYER_DIR))
  {
    if (!entry.is_regular_file() || entry.path().extension() != ".txt")
    {
      continue;
    }
    PlayerFileName = entry.path().filename().string();
    ParsePlayer();
  }
  CloseStatsWho();
}

/***********************************************************
 * Parse player                                            *
 ***********************************************************/

void WhoIsOnline::ParsePlayer()
{ 
  PlayerFileName = PLAYER_DIR + PlayerFileName;
  PlayerFile.open(PlayerFileName);
  if (!PlayerFile.is_open())
  { // We don't care, just return
    return;
  }
  Name      = "";
  Afk       = "";
  Invisible = "";
  Level     = "";
  Online    = "";
  Title     = "";
  while (getline(PlayerFile, Stuff))
  {
    // Player files may use either Windows or Linux line endings.
    if (!Stuff.empty() && Stuff.back() == '\r')
    {
      Stuff.pop_back();
    }
    // Name
    if (StrLeft(Stuff, 5) == "Name:")
    {
      Name = StrRight(Stuff, StrGetLength(Stuff) - 5);
    }
    else
    // AFK
    if (StrLeft(Stuff, 4) == "AFK:")
    {
      Afk = StrRight(Stuff, StrGetLength(Stuff) - 4);
    }
    else
    // Invisible
    if (StrLeft(Stuff, 10) == "Invisible:")
    {
      Invisible = StrRight(Stuff, StrGetLength(Stuff) - 10);
    }
    else
    // Level
    if (StrLeft(Stuff, 6) == "Level:")
    {
      Level = StrRight(Stuff, StrGetLength(Stuff) - 6);
    }
    else
    // Online
    if (StrLeft(Stuff, 7) == "Online:")
    {
      Online = StrRight(Stuff, StrGetLength(Stuff) - 7);
    }
    else
    // Title
    if (StrLeft(Stuff, 6) == "Title:")
    {
      Title = StrRight(Stuff, StrGetLength(Stuff) - 6);
    }
  }
  PlayerFile.close();
  if (Online != "Yes")
  {
    return;
  }
  if (Invisible == "Yes")
  {
    return;
  }
  // Begin stat
  Stuff  = "<stat>";
  Stuff += "\n";
  // Name
  Stuff += "<name>";
  Stuff += EscapeXml(Name);
  Stuff += "</name>";
  Stuff += "\n";
  // Level
  Stuff += "<level>";
  Stuff += EscapeXml(Level);
  Stuff += "</level>";
  Stuff += "\n";
  // AFK
  Stuff += "<afk>";
  if (Afk == "Yes")
  { // Player AFK
    Stuff += "AFK";        
  }
  else
  { // Player not AFK
    Stuff += "_";
  }
  Stuff += "</afk>";
  Stuff += "\n";
  // Title
  Stuff += "<title>";
  if (StrGetLength(Title) < 1)
  { // No title
    Stuff += "_";
  }
  else
  { // Title - strip out color codes
    StrReplace(Title, "&N", "");
    StrReplace(Title, "&K", "");
    StrReplace(Title, "&R", "");
    StrReplace(Title, "&G", "");
    StrReplace(Title, "&Y", "");
    StrReplace(Title, "&B", "");
    StrReplace(Title, "&M", "");
    StrReplace(Title, "&C", "");
    StrReplace(Title, "&W", "");
    Stuff += EscapeXml(Title);
  }
  Stuff += "</title>";
  Stuff += "\n";
  // End stat
  Stuff += "</stat>";
  Stuff += "\n";
  // Write it
  StatsWhoFile << Stuff;
}

string WhoIsOnline::EscapeXml(string Text)
{
  StrReplace(Text, "&", "&amp;");
  StrReplace(Text, "<", "&lt;");
  StrReplace(Text, ">", "&gt;");
  return Text;
}
