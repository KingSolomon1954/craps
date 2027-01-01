//----------------------------------------------------------------
//
// File: Browser.cpp
//
//----------------------------------------------------------------

#include <gui/core/Browser.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace Gui;

//----------------------------------------------------------------
//
// In a group of its own, so that Ctrl-C in the terminal of the game does not end the
// browser, and without what this thread does to signals.
//
bool
Browser::open(const std::string& address)
{
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    for (int file : {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO})
    {
        posix_spawn_file_actions_addopen(&files, file, "/dev/null", O_RDWR, 0);
    }
    sigset_t none;
    sigemptyset(&none);
    posix_spawnattr_t how;
    posix_spawnattr_init(&how);
    posix_spawnattr_setflags(&how, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setsigmask(&how, &none);
    posix_spawnattr_setpgroup(&how, 0);

    std::string program = "xdg-open";
    std::string what    = address;
    char* const words[] = {program.data(), what.data(), nullptr};
    pid_t       process = 0;
    const bool  started = posix_spawnp(&process, program.c_str(), &files, &how, words,
                                       environ) == 0;
    posix_spawnattr_destroy(&how);
    posix_spawn_file_actions_destroy(&files);
    if (started) running_.push_back(process);
    return started;
}

//----------------------------------------------------------------

bool
Browser::failed()
{
    bool bad = false;
    std::erase_if(running_, [&](pid_t process)
    {
        int         status = 0;
        const pid_t ended  = waitpid(process, &status, WNOHANG);
        if (ended == 0) return false;
        if (ended == process && !(WIFEXITED(status) && WEXITSTATUS(status) == 0)) bad = true;
        return true;
    });
    return bad;
}

//----------------------------------------------------------------
