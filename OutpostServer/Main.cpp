#include "pch.h"

#include "QuicLink.h"
#include "RegionHost.h"
#include "Swarm.h"
#include "TickMeter.h"
#include "TickTimer.h"

#include <charconv>

using namespace Neuron;
using namespace Game;

namespace
{

  std::atomic<bool> g_isStopping = false; // Set by Windows on a thread of its own.

  BOOL WINAPI StopOnSignal(DWORD /*_signal*/) noexcept
  {
    g_isStopping = true;
    return TRUE;
  }

  struct Options
  {
    std::uint16_t port = SERVER_PORT;
    std::uint32_t playerCount = 0; // Simulated. Zero for a real server.
    std::uint32_t seconds = 0;     // Until it stops by itself. Zero is never.
  };

  constexpr std::string_view USAGE =
    "OutpostServer [--port <number>] [--measure <simulated players> <seconds>]\n"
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
      if (_words[i] == "--port" && i + 1 < _words.size())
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
  TickMeter Serve(RegionHost& _host, QuicListener& _listener, std::uint32_t _seconds)
  {
    constexpr std::uint32_t TICKS_BETWEEN_REPORTS = 60 * TICKS_PER_SECOND;
    TickTimer timer(TICKS_PER_SECOND);
    TickMeter all;
    TickMeter minute;
    std::size_t lastCount = 0;
    while (!g_isStopping && (_seconds == 0 || all.TickCount() < _seconds * TICKS_PER_SECOND))
    {
      const auto start = std::chrono::steady_clock::now();
      while (std::unique_ptr<QuicLink> link = _listener.Accept())
      {
        if (!_host.Add(std::move(link)))
        {
          Say("Somebody was turned away, because the region is full.");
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
      if (minute.TickCount() == TICKS_BETWEEN_REPORTS)
      {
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

  void Run(const Options& _options)
  {
    RegionHost host;
    QuicListener listener(_options.port);
    Say(std::format("Outpost:Commander server. Listening on UDP port {}. Press Ctrl+C to stop.", _options.port));
    Say(Describe(Serve(host, listener, 0)));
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
