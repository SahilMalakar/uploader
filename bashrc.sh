# .bashrc

# Change the prompt to show the username and current directory with colors
PS1='\[\033[01;33m\](\u)\[\033[00m\]:\[\033[01;34m\]\W\[\033[00m\] '

# edit .bashrc and reload it
alias sconfig='vim ~/.bashrc && . ~/.bashrc'


# General
alias ls='ls -G'
alias ll='ls -l -a'

# System monitoring aliases
alias cpu-usage='mpstat 1'
alias memory-usage='free -h --human'
alias disk-free='df -h'
alias disk-speed='watch -n 1 "sudo iotop -b -n 1 | head -n 2"'
alias net-usage-graph='nload -u H -U H <interface-name>'
alias net-usage='ifstat -i <interface-name> 1'
alias folder-size='du -sh'