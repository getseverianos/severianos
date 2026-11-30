# SeverianOS · colours for the text you read all day
# Sourced from bashrc. Everything here uses the terminal's own sixteen
# colours, so it follows the palette rather than carrying a copy of it.

# ── ls ───────────────────────────────────────────
if [[ -r /usr/share/severian/dircolors ]] && command -v dircolors >/dev/null; then
    eval "$(dircolors -b /usr/share/severian/dircolors)"
fi

# ── grep: the match is the only loud thing ───────
export GREP_COLORS='ms=01;31:mc=01;31:sl=:cx=:fn=33:ln=90:bn=90:se=90'

# ── man pages ────────────────────────────────────
# A man page is bold and underlined text and nothing else, so those two are
# all there is to colour: headings in brass, arguments in teal.
export LESS_TERMCAP_md=$'\e[1;33m'   # bold → brass
export LESS_TERMCAP_me=$'\e[0m'
export LESS_TERMCAP_us=$'\e[4;36m'   # underline → teal
export LESS_TERMCAP_ue=$'\e[0m'
export LESS_TERMCAP_so=$'\e[1;31m'   # the bar at the bottom → ember
export LESS_TERMCAP_se=$'\e[0m'
export LESS_TERMCAP_mb=$'\e[1;31m'
export GROFF_NO_SGR=1                # older groff needs this for the above
export LESS='-R --mouse --wheel-lines=3'
export MANWIDTH=88                   # a line you can read without turning your head
