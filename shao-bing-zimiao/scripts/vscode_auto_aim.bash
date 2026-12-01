# Bash init file used only by the project's VS Code terminal profile.
if [[ -f "$HOME/.bashrc" ]]; then source "$HOME/.bashrc"; fi
source "$(dirname -- "${BASH_SOURCE[0]}")/env_auto_aim.bash"
