#!/bin/bash -e
set +x
echo "####################"
echo "$(basename "$0") Started sourcing shared_to_local_path_converter.sh."
export PYENV_ROOT="/local/home/.pyenv"
export PYENV_SHIMS_PATH="${PYENV_ROOT}/shims"
#export PATH=$PYENV_SHIMS_PATH:$PYENV_ROOT/bin:$PATH
export CONAN_USER_HOME="/local/home"
#Define in case other places uses this argument to run the commands:
#export PYENV_PATH="${PYENV_ROOT}/bin/pyenv"
export CMAKE_PATH="${PYENV_SHIMS_PATH}/cmake"
export CONAN_PATH="${PYENV_SHIMS_PATH}/conan"

#for command_to_check in pyenv python pip conan cmake; do
for command_to_check in python3 conan cmake; do
    echo "################- ${command_to_check} -################"
    command_path="$(which "${command_to_check}")"
    if [ -z "$command_path" ]; then
        echo "Command ${command_to_check} not found in PATH."
        exit 1
    elif [[ "$PYENV_ROOT" == *"$command_path"* ]]; then
        echo "Command ${command_to_check} is not on the local pyenv path."
        exit 1
    else
        which "${command_to_check}"
        "${command_to_check}" --version
        echo ""
    fi
done
echo "$(basename "$0") Ended sourcing shared_to_local_path_converter.sh."
echo "####################"
set -x