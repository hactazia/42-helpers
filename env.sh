_MAKER_DIR="$(dirname "$(readlink -f "${BASH_SOURCE[0]:-$0}")")"
export PATH="$_MAKER_DIR/out:$PATH"
unset _MAKER_DIR
