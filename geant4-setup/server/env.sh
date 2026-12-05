#!/bin/bash
# ============================================================
# lushan 上的 Geant4 11.4.2 环境（自编译，212 MB）
# 用法:  source ~/g4setup/env.sh
# ============================================================
source /opt/rh/gcc-toolset-14/enable
export G4BASE=$HOME/g4setup/geant4-11.4.2
export G4DATA=/cvmfs/geant4.cern.ch/share/data
export PATH=$G4BASE/bin:$PATH
export LD_LIBRARY_PATH=$G4BASE/lib64:/opt/rh/gcc-toolset-14/root/usr/lib64:$LD_LIBRARY_PATH
export G4LEDATA=$G4DATA/G4EMLOW8.8
export G4LEVELGAMMADATA=$G4DATA/PhotonEvaporation6.1.2
export G4RADIOACTIVEDATA=$G4DATA/RadioactiveDecay6.1.2
export G4NEUTRONHPDATA=$G4DATA/G4NDL4.7.1
export G4ENSDFSTATEDATA=$G4DATA/G4ENSDFSTATE3.0
export G4PARTICLEXSDATA=$G4DATA/G4PARTICLEXS4.2
export G4ABLADATA=$G4DATA/G4ABLA3.3
export G4INCLDATA=$G4DATA/G4INCL1.3
export G4PIIDATA=$G4DATA/G4PII1.3
export G4SAIDXSDATA=$G4DATA/G4SAIDDATA2.0
export G4CHANNELINGDATA=$G4DATA/G4CHANNELING2.0
# ROOT（系统自带的 6.38.04）
export ROOTSYS=/usr
# --- 让 find_package(EXPAT) 通过 CMAKE_PREFIX_PATH 找到 expat ---
export CMAKE_PREFIX_PATH=$G4BASE:$HOME/g4local/root/usr${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}
