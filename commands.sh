# 1. Update package lists
sudo apt update

# 2. Install Vim, C/C++ tools, mpstat (sysstat), and SDKMAN! dependencies
sudo apt install -y vim build-essential git gdb net-tools ifstat sysstat iotop curl zip unzip

# 3. Install SDKMAN!
curl -s "https://get.sdkman.io" | bash

# 4. Refresh your sdshell environment to use SDKMAN!
source "$HOME/.sdkman/bin/sdkman-init.sh"

# 5. Install Java (Temurin 21 example - replace with your specific version ID)
sdk install java 26-tem