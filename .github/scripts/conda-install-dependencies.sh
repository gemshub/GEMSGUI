#!/bin/bash
# The sources are built in a new temporary folder. Only this user can open it, and it stays until the script ends
BUILD_ROOT=$(mktemp -d) || exit 1
trap 'cd / && rm -rf "$BUILD_ROOT"' EXIT

if [ "$(uname)" == "Darwin" ]; then
    EXTN=dylib
elif [ "$(expr substr $(uname -s) 1 5)" == "Linux" ]; then
    EXTN=so
fi

threads=4
BRANCH_CFUN=refresh_logging
BRANCH_TFUN=fix-dependency
BRANCH_GEMS3K=master

# Uncomment what is necessary to reinstall by force 
#rm -f  ${CONDA_PREFIX}/lib/libGEMS3K.$EXTN
#rm -f ${CONDA_PREFIX}/lib/libGEM2MT.$EXTN

# ChemicalFun library
# if no ChemicalFun installed in /usr/local/lib/ (/usr/local/include/ChemicalFun)
test -f ${CONDA_PREFIX}/libChemicalFun.$EXTN || {

        # Building thermofun library
        mkdir -p "$BUILD_ROOT/src" && \
        cd "$BUILD_ROOT/src" && \
        git clone --recurse-submodules https://github.com/thermohub/chemicalfun.git -b $BRANCH_CFUN  && \
        cd chemicalfun && \
        mkdir -p build && \
        cd build && \
        cmake .. -DCMAKE_CXX_FLAGS=-fPIC -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=${CONDA_PREFIX}  && \
        make -j $threads && \
        sudo make install

        # Removing generated build files
        cd ~
        #rm -rf "$BUILD_ROOT/src"
}


# ThermoFun library
# if no ThermoFun installed in /usr/local/lib/libThermoFun.a (/usr/local/include/ThermoFun)
test -f ${CONDA_PREFIX}/lib/libThermoFun.$EXTN || {

        # Building thermofun library
        mkdir -p "$BUILD_ROOT/src" && \
        cd "$BUILD_ROOT/src" && \
        git clone https://github.com/thermohub/thermofun.git -b $BRANCH_TFUN && \
        cd thermofun && \
        mkdir -p build && \
        cd build && \
        cmake .. -DCMAKE_CXX_FLAGS=-fPIC -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=${CONDA_PREFIX} && \
        make -j $threads && \
        sudo make install

        # Removing generated build files
        cd ~
        #rm -rf "$BUILD_ROOT/src"
}


# GEMS3K library
# if no GEMS3K installed in /usr/local/lib/libGEMS3K.so (/usr/local/include/GEMS3K)
test -f ${CONDA_PREFIX}/lib/libGEMS3K.$EXTN || {

        # Building GEMS3k library
        mkdir -p "$BUILD_ROOT/src" && \
        cd "$BUILD_ROOT/src" && \
        git clone https://github.com/sdmytrievs/GEMS3K.git -b $BRANCH_GEMS3K && \
        cd GEMS3K && \
        mkdir -p build && \
        cd build && \
        cmake .. -DCMAKE_CXX_FLAGS=-fPIC -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=${CONDA_PREFIX} && \
        make -j4 && \
        sudo make install

        # Removing generated build files
        cd ~
        #rm -rf "$BUILD_ROOT/src"
}

