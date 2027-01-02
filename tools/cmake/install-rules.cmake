# -----------------------------------------------------------------
#
# What "install" puts where. Used by the release build and available to
# anyone who wants to package the game:
#
#   cmake --install _build/prod --prefix /usr/local
#   DESTDIR=/tmp/stage cmake --install _build/prod --prefix /usr
#
#   <prefix>/bin/royalcraps
#   <prefix>/share/royalcraps/config|players|tables/   packaged game files
#   <prefix>/share/doc/royalcraps/                      Readme, changelog,
#                                                       LICENSE
#
# The game finds <prefix>/share/royalcraps from <prefix>/bin, or from
# /usr/local or /usr, so an install anywhere under those works. Nothing is
# placed in a player's own areas; the game seeds those on first run.
#
# fonts/ and images/ are not installed. Only the GUI reads them, and it is not
# released yet. Nothing reads audio/ yet.
#
# The third-party notices are not installed by this file. The release
# packaging step generates them from docs/src/licenses.
#
# -----------------------------------------------------------------

include(GNUInstallDirs)

install(TARGETS ${APP_EXEC}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

set(rcShareDir ${CMAKE_INSTALL_DATADIR}/royalcraps)
install(DIRECTORY
    ${PROJECT_TOP}/assets/config
    ${PROJECT_TOP}/assets/players
    ${PROJECT_TOP}/assets/tables
    DESTINATION ${rcShareDir}
    FILES_MATCHING PATTERN "*.yaml"
)

set(rcDocDir ${CMAKE_INSTALL_DATADIR}/doc/royalcraps)
install(FILES
    ${PROJECT_TOP}/Readme.md
    ${PROJECT_TOP}/etc/changelog.md
    DESTINATION ${rcDocDir}
)
install(FILES ${PROJECT_TOP}/etc/License
    DESTINATION ${rcDocDir}
    RENAME LICENSE
)
unset(rcShareDir)
unset(rcDocDir)
