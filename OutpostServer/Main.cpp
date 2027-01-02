#include "pch.h"

#include "AddressLookup.h"
#include "CommanderArchive.h"
#include "OwnAddress.h"
#include "QuicLink.h"
#include "RegionHost.h"
#include "SafeFile.h"
#include "ServerProgram.h"
#include "Swarm.h"
#include "TickMeter.h"
#include "TickTimer.h"
#include "UserFolders.h"

#include <winrt/base.h>

#include <charconv>

using namespace Neuron;
using namespace Game;

namespace
{

  std::atomic<bool> g_isStopping = false; // Set by Windows on a thread of its own.

  std::atomic<bool> g_isDone = false;

  BOOL WINAPI StopOnSignal(DWORD _signal) noexcept
  {
    g_isStopping = true;
    if (_signal != CTRL_C_EVENT && _signal != CTRL_BREAK_EVENT)
    {
      g_isDone.wait(false); // The window is closed, and Windows ends the program as soon as this returns, or after a few seconds.
    }
    return TRUE;
  }

  /// The game that started this server holds the other end of the input. When that game is gone, however it ended, so is the input.
  void StopWithTheGame() noexcept
  {
    std::array<char, 64> ignored{};
    DWORD readBytes = 0;
    while (ReadFile(GetStdHandle(STD_INPUT_HANDLE), ignored.data(), static_cast<DWORD>(ignored.size()), &readBytes, nullptr) != FALSE &&
           readBytes > 0)
    {
    }
    g_isStopping = true;
  }

  /// Of two servers on one port only one can work. Kept as long as the program runs.
  class OnlyOne
  {
  public:
    explicit OnlyOne(std::uint16_t _port)
      : m_mutex(CreateMutexW(nullptr, FALSE, std::format(L"Local\\OutpostServer-{}", _port).c_str())),
        m_isFirst(GetLastError() != ERROR_ALREADY_EXISTS)
    {
    }
    [[nodiscard]] bool IsFirst() const noexcept
    {
      return m_isFirst;
    }

  private:
    winrt::handle m_mutex;
    bool m_isFirst;
  };

  struct Options
  {
    bool isForGame = false; // A game started it for itself.
    std::uint16_t port = SERVER_PORT;
    std::uint32_t playerCount = 0; // Simulated. Zero for a real server.
    std::uint32_t seconds = 0;     // Until it stops by itself. Zero is never.
  };

  constexpr std::string_view USAGE =
    "OutpostServer [--for-game] [--port <number>] [--measure <simulated players> <seconds>]\n"
    "  --for-game Stops when the standard input ends. The game starts its own server with it.\n"
    "  --port     The UDP port to listen on, 27437 when it is left out.\n"
    "  --measure  Lets simulated players connect over the network of this computer, and tells how it went.\n";

  std::optional<std::uint32_t> NumberIn(std::string_view _text, std::uint32_t _highest) noexcept
  {
    std::uint32_t number = 0;
    const std::span<const char> letters(_text);
    const char* end = letters.data() + letters.size();
    const auto [last, error] = std::from_chars(letters.data(), end, number);
    return error == std::errc{} && last == end && number >= 1 && number <= _highest ? std::optional{number} : std::nullopt;
  }

  /// Nothing when somebody typed something else.
  std::optional<Options> ReadOptions(std::span<const std::string_view> _words) noexcept
  {
    constexpr std::uint32_t HIGHEST_PORT = 65535;
    constexpr std::uint32_t MOST_PLAYERS = 2000;
    constexpr std::uint32_t LONGEST_SECONDS = 86400;
    Options options;
    for (std::size_t i = 0; i < _words.size();)
    {
      if (_words[i] == FOR_GAME_OPTION)
      {
        options.isForGame = true;
        ++i;
      }
      else if (_words[i] == "--port" && i + 1 < _words.size())
      {
        const std::optional<std::uint32_t> port = NumberIn(_words[i + 1], HIGHEST_PORT);
        if (!port.has_value())
        {
          return std::nullopt;
        }
        options.port = static_cast<std::uint16_t>(*port);
        i += 2;
      }
      else if (_words[i] == "--measure" && i + 2 < _words.size())
      {
        const std::optional<std::uint32_t> players = NumberIn(_words[i + 1], MOST_PLAYERS);
        const std::optional<std::uint32_t> seconds = NumberIn(_words[i + 2], LONGEST_SECONDS);
        if (!players.has_value() || !seconds.has_value())
        {
          return std::nullopt;
        }
        options.playerCount = *players;
        options.seconds = *seconds;
        i += 3;
      }
      else
      {
        return std::nullopt;
      }
    }
    return options;
  }

  void Say(std::string_view _text)
  {
    std::cout << _text << '\n' << std::flush; // At once, also into a file.
  }

  std::string Describe(const TickMeter& _meter)
  {
    return std::format("{} ticks, {:.2f}% on time, {:.2f} ms on average, {:.2f} ms at worst", _meter.TickCount(), _meter.OnTimePercent(),
                       _meter.AverageMilliseconds(), _meter.WorstMilliseconds());
  }

  /// Plays until somebody stops it, or until the time is over.
  TickMeter Serve(RegionHost& _host, QuicListener& _listener, std::uint32_t _seconds, const CommanderArchive* _archive = nullptr)
  {
    constexpr std::uint32_t TICKS_BETWEEN_REPORTS = 60 * TICKS_PER_SECOND;
    TickTimer timer(TICKS_PER_SECOND);
    TickMeter all;
    TickMeter minute;
    std::size_t lastCount = 0;
    std::size_t lastRefusedCount = 0;
    while (!g_isStopping && (_seconds == 0 || all.TickCount() < _seconds * TICKS_PER_SECOND))
    {
      const auto start = std::chrono::steady_clock::now();
      while (std::unique_ptr<QuicLink> link = _listener.Accept())
      {
        _host.Add(std::move(link));
        if (_seconds == 0)
        {
          Say("A game has reached this server."); // So whoever looks for a mistake knows that it is not in between.
        }
      }
      _host.Step();
      const float workSeconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();
      const float lateSeconds = timer.WaitForNext();
      all.Add(workSeconds, lateSeconds);
      minute.Add(workSeconds, lateSeconds);
      if (_seconds == 0 && _host.CommanderCount() != lastCount)
      {
        lastCount = _host.CommanderCount();
        Say(std::format("{} commanders are here.", lastCount));
      }
      if (_host.RefusedCount() != lastRefusedCount)
      {
        lastRefusedCount = _host.RefusedCount();
        Say("Somebody was turned away, because the region is full or they have another version of the game.");
      }
      if (minute.TickCount() == TICKS_BETWEEN_REPORTS)
      {
        if (_archive != nullptr && !_archive->IsWriting())
        {
          Say("The disk refuses the commanders. They are lost when the server stops now.");
        }
        constexpr float GOOD_PERCENT = 99.0F;
        if (minute.OnTimePercent() < GOOD_PERCENT)
        {
          Say("Too slow in the last minute: " + Describe(minute));
        }
        minute = {};
      }
    }
    return all;
  }

  /// Where the commanders are kept. A server on another port is another server.
  std::filesystem::path FolderFor(std::uint16_t _port)
  {
    for (const std::filesystem::path& folder : UserFolders(GAME_FOLDER))
    {
      std::error_code ignored;
      const std::filesystem::path trial = folder / L"server-trial.tmp";
      if (WriteSafely(trial, {}))
      {
        std::filesystem::remove(trial, ignored);
        return folder / (_port == SERVER_PORT ? std::wstring(L"Server") : std::format(L"Server-{}", _port));
      }
    }
    throw std::runtime_error("Windows gives the server no place for the commanders.");
  }

  /// Tells where the games look for the server, when that is somewhere else. Not longer than somebody wants to wait for it.
  void CheckName()
  {
    constexpr int LONGEST_MILLISECONDS = 3000;
    constexpr int STEP_MILLISECONDS = 20;
    const AddressLookup lookup{std::string(SERVER_ADDRESS)};
    for (int waited = 0; waited < LONGEST_MILLISECONDS && !lookup.Found().has_value(); waited += STEP_MILLISECONDS)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(STEP_MILLISECONDS));
    }
    const std::vector<std::string> found = lookup.Found().value_or(std::vector<std::string>{});
    if (found.empty())
    {
      Say(std::format("This computer does not know {}, where the games look for the server.", SERVER_ADDRESS));
    }
    else if (std::ranges::none_of(found, [](const std::string& _one) { return IsOwnAddress(_one); }))
    {
      Say(std::format("The games look for the server at {}. That leads to {}, and not to this computer.", SERVER_ADDRESS, found.front()));
    }
  }

  void Run(const Options& _options)
  {
    const std::filesystem::path folder = FolderFor(_options.port);
    CommanderArchive archive(folder);
    QuicListener listener(_options.port);
    RegionHost host(1, Scenario::Salvage, &archive, listener.Mark());
    Say(std::format("Outpost:Commander server. Listening on UDP port {}.{}", _options.port,
                    _options.isForGame ? " It stops together with the game." : " Press Ctrl+C to stop."));
    const std::u8string place = folder.u8string();
    Say(std::format("It knows {} commanders, from {}.", archive.Count(), std::string(place.begin(), place.end())));
    Say("Its mark is " + HexOf(listener.Mark()) + ".");
    std::string addresses;
    for (const std::string& address : OwnAddresses())
    {
      addresses += addresses.empty() ? address : ", " + address;
    }
    Say(std::format("This computer has the address {}.", addresses.empty() ? "of no network" : addresses));
    if (_options.isForGame)
    {
      std::thread(&StopWithTheGame).detach(); // It waits in Windows, and the end of the program ends it.
      Say(SERVER_READY);
    }
    else
    {
      CheckName();
    }
    const TickMeter meter = Serve(host, listener, 0, &archive);
    host.KeepAll();
    archive.Finish();
    Say(archive.IsWriting() ? "Every commander is saved." : "The disk refused the commanders. What they did last is lost.");
    Say(Describe(meter));
  }

  /// Returns whether everybody came in and heard the server. How fast it was is only told: that depends on the computer.
  bool Measure(const Options& _options)
  {
    const auto count = static_cast<std::size_t>(_options.playerCount);
    RegionHost host((count + MAX_COMMANDERS - 1) / MAX_COMMANDERS, Scenario::FightOnly);
    QuicListener listener(_options.port);
    Swarm swarm("127.0.0.1", _options.port, count);
    std::atomic<bool> isOver = false;
    std::exception_ptr problem;
    std::thread players(
      [&]
      {
        try
        {
          TickTimer timer(TICKS_PER_SECOND);
          while (!isOver)
          {
            swarm.Step();
            static_cast<void>(timer.WaitForNext());
          }
        }
        catch (...)
        {
          problem = std::current_exception();
          g_isStopping = true;
        }
      });
    const TickMeter meter = Serve(host, listener, _options.seconds);
    isOver = true;
    players.join();
    if (problem != nullptr)
    {
      std::rethrow_exception(problem);
    }
    Say(Describe(meter));
    Say(std::format("{} of {} simulated players arrived, and heard {:.1f}% of the pictures.", swarm.ArrivedCount(), count,
                    swarm.HeardPercent()));
    constexpr float ENOUGH_PERCENT = 90.0F;
    return swarm.ArrivedCount() == count && swarm.HeardPercent() > ENOUGH_PERCENT;
  }

} // namespace

int main(int _count, char** _words)
{
  // Whatever happens below, the window may close after it.
  const auto sayDone = [](const void*) noexcept
  {
    g_isDone = true;
    g_isDone.notify_all();
  };
  const std::unique_ptr<const void, decltype(sayDone)> done(&g_isDone, sayDone);
  try
  {
    const std::vector<std::string_view> words(_words + 1, _words + _count);
    const std::optional<Options> options = ReadOptions(words);
    if (!options.has_value())
    {
      std::cout << USAGE;
      return 2;
    }
    SetConsoleCtrlHandler(&StopOnSignal, TRUE);
    const OnlyOne onlyOne(options->port);
    if (!onlyOne.IsFirst())
    {
      Say("This computer has a server on that port already.");
      return SERVER_RUNS_ALREADY;
    }
    if (options->playerCount > 0)
    {
      return Measure(*options) ? 0 : 1;
    }
    Run(*options);
    return 0;
  }
  catch (const std::exception& error)
  {
    std::fputs(error.what(), stderr); // A stream could throw again.
    return 1;
  }
  catch (...)
  {
    return 1;
  }
}
