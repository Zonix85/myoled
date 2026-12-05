savedcmd_myoled.mod := printf '%s\n'   myoled.o | awk '!x[$$0]++ { print("./"$$0) }' > myoled.mod
