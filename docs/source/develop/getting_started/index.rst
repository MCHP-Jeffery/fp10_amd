.. _getting_started:

Getting Started Guide
#####################

Setup Development Environment
*****************************

https://docs.zephyrproject.org/2.7.0/getting_started/index.html

Please make sure Zephyr version you choose is v2.7.0.
Below is based on Ubuntu OS or Ubuntu terminal on WSL. 
You can select operating system you are using to setup Zephyr environment.

.. figure:: img/zephyr-version2.7.0.png
   :width: 200px
   :name: zephur-version

   Zephyr v2.7.0

.. _host_setup:

.. rst-class:: numbered-step

Install Ubuntu Terminal on Windows
**********************************

https://ubuntu.com/wsl

.. figure:: img/ubuntu-wsl.png
   :width: 600px
   :name: ubuntu-wsl
   
   Ubutntu WSL

Update OS and Install openssh
*****************************

.. code-block:: bash

   sudo apt update
   sudo apt upgrade
   sudo apt install git repo nano openssh-client

Gerrit SSH Setup
****************

Suppose you have set up Git and Repo on Cygwin before. Copy .ssh from cygwin to the Linux file system root directory:   

.. figure:: img/wslpath.png
   :width: 300px
   :name: ubuntu-wslpath
   
   Ubutntu WSL Path

.. figure:: img/wsldirectory.png
   :width: 300px
   :name: ubuntu-wsl-directory
   
   Ubutntu WSL Directory

If you have not set up Gerrit SSH, please refer to
https://confluence.amd.com/pages/viewpage.action?spaceKey=BIOSC&title=Git-01+Install+Git+and+Repo

Change File Permissions and test configuration

.. code-block:: bash

   chmod 0600 ~/.ssh/*
   ssh gerritgitmaster

.. figure:: img/sshgerrit.png
   :width: 300px
   :name: ssh-gerritgitmaster
   
   Test Configuration

If it still has permission problem, please try sudo command.

.. _install-required-tools:

.. rst-class:: numbered-step

Install Dependencies
********************

The current minimum required version for the main dependencies are:

.. list-table::
   :header-rows: 1

   * - Tool
     - Min. Version

   * - `CMake <https://cmake.org/>`_
     - 3.20.0

   * - `Python <https://www.python.org/>`_
     - 3.6

   * - `Devicetree compiler <https://www.devicetree.org/>`_
     - 1.4.6

   * - `Perl <https://www.perl.org/>`_
     - 5.34.0

#. Download, inspect and execute the Kitware archive script to add the Kitware APT repository to your sources list. 
   A detailed explanation of kitware-archive.sh can be found here kitware third-party apt repository:
   
   .. code-block:: bash

      wget https://apt.kitware.com/kitware-archive.sh
      sudo bash kitware-archive.sh

#. Use ``apt`` to install the required dependencies:
   
   .. code-block:: bash

      sudo apt install --no-install-recommends git cmake ninja-build gperf \
        ccache dfu-util device-tree-compiler wget \
        python3-dev python3-pip python3-setuptools python3-tk python3-wheel xz-utils file \
        make gcc gcc-multilib g++-multilib libsdl2-dev perl

#. Verify the versions of the main dependencies installed on your system by entering:

   .. code-block:: bash

      cmake --version
      python3 --version
      dtc --version
      perl --version

It is suggested to use Python virtual environment if you have other things to do with Ubuntu.

.. _install-west:

.. rst-class:: numbered-step

Install West
************

Python is used by the ``west`` meta-tool as well as by many scripts invoked by
the build system.

.. code-block:: bash

   pip3 install --user -U west
   echo 'export PATH=~/.local/bin:"$PATH"' >> ~/.bashrc
   source ~/.bashrc

Download and Install bzip2
**************************

.. code-block:: bash

   sudo apt install bzip2

Download and Install Zephyr SDK
*******************************

It should not have any warning or error message when you install SDK.

.. code-block:: bash

   cd ~
   wget https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.13.2/zephyr-sdk-0.13.2-linux-x86_64-setup.run
   chmod +x zephyr-sdk-0.13.2-linux-x86_64-setup.run
   ./zephyr-sdk-0.13.2-linux-x86_64-setup.run -- -d ~/zephyr-sdk-0.13.2

.. note:: It should not have any warning or error message when you install SDK.

Get AMD Zephyr EC Code
**********************

http://gerrit-git.amd.com/admin/repos/BIOS/ec/Client/Components/EC/ZephyrEC

.. code-block:: none

   ZephyrEC
   ├── .west                   west configuration file
   ├── ecfwwork/modules        Zephyr RTOS modules includes EC SoC HAL    
   ├── ecfwwork/zephyr_fork    Snapshot from Zephyr RTOS             
   └── ecfw-zephyr             EC-FW application  

Export a Zephyr CMake Package
*****************************

This allows CMake to automatically load boilerplate code required for building Zephyr applications.

.. code-block:: bash

   cd ecfwwork/zephyr_fork    
   west zephyr-export

Zephyr's scripts/requirements.txt file declares additional Python dependencies. Install them with pip3.

.. code-block:: bash

   pip3 install --user -r ./ecfwwork/zephyr_fork/scripts/requirements.txt

Building and Flashing
*********************

Set zephyr environment variables.

   .. code-block:: bash

      cd ecfwwork/zephyr_fork    
      source zephyr-env.sh

Build EC FW

   .. code-block:: bash

      cd ecfw-zephyr    
      west build -c -p auto -b mec1701_rmb

Build EC FW by Select Options

   .. code-block:: bash

      cd ecfw-zephyr    
      ./zephyrbuild.sh

   .. figure:: img/select-option.png
      :width: 600px
      :name: ec-select-option
   
      Select Option for MultiBoard

Flash EC-FW

   After generating zephyr.bin, proceed to use the microchip tool mec2016_spi_gen_lxr_x64 (for MEC1701) 
   and mec172x_spi_gen_lin_x86_64 (for MEC172X) in order to create the final binary. 
   This binary is what you need to flash in your spi nor. MEC1701/MEC172X loads its firmware from external flash after POR. 
   On AMD CRB, the EC-FW is included in System BIOS SPI ROM. Copy the final binary to the BIOS binary file’s specific region. 
   After inserting AC, MEC1701/MEC172X would start to load EC firmware.

