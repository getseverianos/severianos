#!/usr/bin/env bash
# SeverianOS build
#
#   ./build.sh check      verify that every dependency exists in the Arch repos
#   ./build.sh packages   build all packages in packages/ (as your user)
#   ./build.sh repo       create the local [severian] repo from the built packages
#   ./build.sh verify     check the built packages before they go out
#   ./build.sh iso        build the ISO with that repo (asks for sudo)
#   ./build.sh all        check + packages + repo + verify + iso
#   ./build.sh publish    upload the signed repo to GitHub (PUBLISH_REPO, PUBLISH_TAG)
#   ./build.sh release    tag v$(cat VERSION) and create a DRAFT GitHub release with the ISO
#   ./build.sh clean      remove build/
#
# Settings: config.sh
set -euo pipefail

ROOT=$(cd "$(dirname "$0")" && pwd)
# shellcheck source=config.sh
. "$ROOT/config.sh"
BUILD=$ROOT/build
REPO=$BUILD/repo
PROFILE=$BUILD/profile
WORK=$BUILD/work
OUT=${OUT_DIR:-$ROOT/out}
VERSION=$(cat "$ROOT/VERSION" 2>/dev/null || echo 0.0.0)

E=$'\e[38;2;181;82;59m'; G=$'\e[38;2;127;154;101m'; M=$'\e[38;2;111;106;98m'; R=$'\e[0m'
step() { printf '\n%s●%s %s\n' "$E" "$R" "$*"; }
ok()   { printf '  %s✓%s %s\n' "$G" "$R" "$*"; }
note() { printf '  %s%s%s\n' "$M" "$*" "$R"; }
die()  { printf '  %s✗ %s%s\n' "$E" "$*" "$R" >&2; exit 1; }

[[ $EUID -ne 0 ]] || die "run build.sh as your normal user (it calls sudo itself)"

pkgdirs() { find "$ROOT/packages" -mindepth 2 -maxdepth 2 -name PKGBUILD -printf '%h\n' | sort; }

check() {
    step "Checking dependencies"
    for tool in makepkg repo-add fakeroot mkarchiso; do
        command -v "$tool" >/dev/null || die "$tool missing – sudo pacman -S --needed base-devel archiso"
    done
    local deps=() d missing=0
    for d in $(pkgdirs); do
        # shellcheck disable=SC1091
        mapfile -t -O "${#deps[@]}" deps < <(cd "$d" && depends=() && . ./PKGBUILD && printf '%s\n' "${depends[@]}")
    done
    mapfile -t -O "${#deps[@]}" deps < <(grep -v '^\s*#' "$ROOT/iso/packages.x86_64" | grep -v '^\s*$')
    for d in $(printf '%s\n' "${deps[@]}" | sed 's/[<>=].*//' | sort -u); do
        [[ $d == severian-* ]] && continue
        pacman -Si "$d" >/dev/null 2>&1 || { printf '  %s✗ not in the repos: %s%s\n' "$E" "$d" "$R"; missing=1; }
    done
    (( missing == 0 )) || die "fix the package names above"
    ok "all dependencies available"
    if [[ -n $GPG_KEY ]]; then
        gpg --list-secret-keys "$GPG_KEY" >/dev/null 2>&1 || die "signing key $GPG_KEY not in your GPG keyring"
        local kr=$ROOT/packages/severian-keyring/files/usr/share/pacman/keyrings
        if [[ ! -s $kr/severian.gpg ]]; then
            gpg --export --armor "$GPG_KEY" > "$kr/severian.gpg"
            note "exported the public key to packages/severian-keyring/ – commit it"
        fi
        grep -q "^${GPG_KEY}:" "$kr/severian-trusted" || die "$GPG_KEY is not listed in severian-trusted"
        ok "signing key $GPG_KEY"
    else
        note "GPG_KEY empty – packages and ISO will be unsigned"
    fi
}

packages() {
    step "Building packages"
    mkdir -p "$REPO" "$BUILD/makepkg"
    local sign=() d
    [[ -n $GPG_KEY ]] && sign=(--sign --key "$GPG_KEY")
    # Ask for the passphrase now and once, not in the middle of seven
    # packages, where a missed prompt leaves half of them unsigned.
    if [[ -n $GPG_KEY ]]; then
        echo test | gpg --quiet --local-user "$GPG_KEY" --output /dev/null --yes --sign \
            || die "signing does not work, so nothing was built – try: echo test | gpg -u $GPG_KEY --sign >/dev/null"
        ok "signing works"
    fi
    # severian-live is the one package that is compiled
    command -v gcc >/dev/null && command -v wayland-scanner >/dev/null \
        || die "gcc or wayland-scanner missing – sudo pacman -S --needed base-devel wayland"
    export SEVERIAN_REPO_URL=$REPO_URL
    if [[ -n $GPG_KEY ]]; then export SEVERIAN_REPO_SIGLEVEL=Required; else export SEVERIAN_REPO_SIGLEVEL='Optional TrustAll'; fi
    for d in $(pkgdirs); do
        ( cd "$d" && PKGDEST=$REPO BUILDDIR=$BUILD/makepkg PKGEXT=.pkg.tar.zst \
            makepkg --force --clean --cleanbuild --nodeps --noconfirm "${sign[@]}" >/dev/null ) \
            || die "makepkg failed in ${d##*/} – run it there by hand to see why"
        ok "${d##*/}"
    done
}

repo() {
    step "Creating the [severian] repo"
    [[ -d $REPO ]] || die "no packages built yet – ./build.sh packages"
    local d name files
    # keep only the newest file of each package
    for d in $(pkgdirs); do
        name=${d##*/}
        mapfile -t files < <(find "$REPO" -maxdepth 1 -name "$name-[0-9]*.pkg.tar.zst" -printf '%f\n' | sort -V)
        (( ${#files[@]} > 1 )) && for f in "${files[@]:0:${#files[@]}-1}"; do rm -f "$REPO/$f" "$REPO/$f.sig"; done
    done
    rm -f "$REPO"/severian.{db,files}*
    local sign=(); [[ -n $GPG_KEY ]] && sign=(--sign --key "$GPG_KEY")
    repo-add -q "${sign[@]}" "$REPO/severian.db.tar.zst" "$REPO"/*.pkg.tar.zst
    ok "$(find "$REPO" -name '*.pkg.tar.zst' | wc -l) packages in $REPO"
}

# Catch the 0.3.1 class of bug before anything is published: a file we ship
# that another package already owns breaks every "pacman -Syu" with
# "conflicting files". Shipping is also the only moment we can still fix it.
#   ./build.sh verify
_owners() {   # paths on stdin -> "package<TAB>path" for each path a repo package owns
    local -a paths
    mapfile -t paths
    (( ${#paths[@]} )) || return 0
    # pacman -F exits nonzero for every path nobody owns, which is most of ours
    { pacman -F -- "${paths[@]}" 2>/dev/null || true; } | awk '
        {
            # What pacman -F really prints for an exact path:
            #   usr/bin/sevbattery is owned by severian/severian-tools 0.1.0-16
            if (match($0, / is owned by /)) {
                path = substr($0, 1, RSTART - 1)
                rest = substr($0, RSTART + RLENGTH)
                split(rest, a, /[[:space:]]+/)
                pkg = a[1]; sub(/^[^\/]*\//, "", pkg)
                sub(/^\//, "", path)
                print pkg "\t" path
                next
            }
            # "repo/pkg 1.2-3", on its own or followed by indented paths
            if (/^[^[:space:]]/) {
                pkg = $1; sub(/^[^\/]*\//, "", pkg)
                if (NF >= 3) { p = $3; sub(/^\//, "", p); print pkg "\t" p }
                next
            }
            if (NF) {
                gsub(/^[[:space:]]+|[[:space:]]+$/, ""); sub(/^\//, "")
                print pkg "\t" $0
            }
        }
    '
}

# A check that finds nothing has to prove it ran at all. Asking only "was the
# output non-empty" is not enough: a misread line is also non-empty, which is
# exactly how 100 of our own files once came back as foreign.
_owners_selftest() {
    local got
    got=$(printf 'usr/bin/bash\n' | _owners)
    [[ $got == $'bash\tusr/bin/bash' ]] || die \
        "the ownership check cannot read pacman -F: expected 'bash<TAB>usr/bin/bash', got '${got:-nothing}'"
}

verify() {
    step "Verifying the built packages"
    [[ -d $REPO ]] || die "no packages built yet – ./build.sh packages"
    command -v bsdtar >/dev/null || die "bsdtar missing – sudo pacman -S libarchive"
    local -a pkgs
    mapfile -t pkgs < <(find "$REPO" -maxdepth 1 -name '*.pkg.tar.zst' | sort)
    (( ${#pkgs[@]} )) || die "no packages in $REPO"

    local work=$BUILD/verify p name f out
    rm -rf "$work"; mkdir -p "$work" "$work/home"

    # 1. every shipped script must at least parse
    local bad=0
    for f in "$ROOT"/packages/*/*.install; do
        [[ -e $f ]] || continue
        bash -n "$f" || { printf '  %s✗ syntax error: %s%s\n' "$E" "${f#$ROOT/}" "$R"; bad=1; }
    done
    while read -r f; do
        if head -c 100 "$f" | grep -q bash; then
            bash -n "$f" ||
                { printf '  %s✗ syntax error: %s%s\n' "$E" "${f#$ROOT/}" "$R"; bad=1; }
        elif head -c 100 "$f" | grep -q python; then
            # ast.parse, not py_compile: py_compile drops a __pycache__ next to
            # the source, and that would end up inside the package.
            python3 -c 'import ast,sys; ast.parse(open(sys.argv[1]).read())' "$f" ||
                { printf '  %s✗ syntax error: %s%s\n' "$E" "${f#$ROOT/}" "$R"; bad=1; }
        fi
    done < <(find "$ROOT"/packages/*/files/usr/bin -type f 2>/dev/null)
    (( bad == 0 )) || die "fix the scripts above"
    ok "every shipped script parses"

    # 2. collect what we ship: "our-package<TAB>path"
    for p in "${pkgs[@]}"; do
        name=${p##*/}; name=${name%-*-*-*.pkg.tar.zst}
        # awk, not grep: severian-desktop is a meta package with no files at all,
        # and "grep found nothing" plus pipefail would end the script right here
        bsdtar -tf "$p" | awk -v n="$name" '!/\/$/ && !/^\./ { print n "\t" $0 }'
    done > "$work/ours"
    ok "$(wc -l < "$work/ours") files in ${#pkgs[@]} packages"

    # 3. no path in two of our own packages (pacman would refuse that too)
    awk -F'\t' '{ who[$2] = who[$2] " " $1; n[$2]++ }
                END { for (f in n) if (n[f] > 1) printf "  %s is in:%s\n", f, who[f] }' \
        "$work/ours" | sort > "$work/dup"
    if [[ -s $work/dup ]]; then
        cat "$work/dup" >&2
        die "two severian packages ship the same file"
    fi
    ok "no file is in two severian packages"

    # 4. no path that belongs to a package in the Arch repos
    if ! compgen -G '/var/lib/pacman/sync/*.files' >/dev/null ||
       [[ -z $(find /var/lib/pacman/sync -maxdepth 1 -name '*.files' -mtime -2 2>/dev/null) ]]; then
        note "refreshing the pacman file database (sudo pacman -Fy)"
        sudo pacman -Fy >/dev/null || die "pacman -Fy failed"
    fi
    # prove the check works before a clean result is allowed to mean anything
    _owners_selftest
    cut -f2 "$work/ours" | _owners | awk -F'\t' '$1 !~ /^severian-/' | sort -u > "$work/all-foreign"
    # packages/.verify-allow holds paths we knowingly share (one per line) – keep it empty
    local allow=$ROOT/packages/.verify-allow
    if [[ -s $allow ]]; then
        grep -v -x -F -f <(grep -v '^\s*#' "$allow" | grep -v '^\s*$') \
            <(cut -f2 "$work/all-foreign") > "$work/keep" || true
        awk -F'\t' 'NR==FNR { k[$0]; next } $2 in k' "$work/keep" "$work/all-foreign" > "$work/foreign"
        note "$(( $(wc -l < "$work/all-foreign") - $(wc -l < "$work/foreign") )) finding(s) allowed by packages/.verify-allow"
    else
        mv "$work/all-foreign" "$work/foreign"
    fi
    if [[ -s $work/foreign ]]; then
        while IFS=$'\t' read -r owner path; do
            name=$(awk -F'\t' -v p="$path" '$2 == p { print $1; exit }' "$work/ours")
            printf '  %s✗ %s%s\n    ours: %s   belongs to: %s\n' "$E" "$path" "$R" "${name:-?}" "$owner"
        done < "$work/foreign"
        note "use our own path (/usr/share/severian/…) and a drop-in instead – see 0.3.1"
        die "$(wc -l < "$work/foreign") file(s) already belong to another package"
    fi
    ok "no file belongs to another package"

    # 5. the defaults must render exactly the files we ship. sevconf can check
    #    this against a checkout, so the drift is caught here and not after
    #    someone installs it.
    local cfg=$ROOT/packages/severian-config/files
    local sevconf=$ROOT/packages/severian-tools/files/usr/bin/sevconf
    if [[ -x $sevconf && -d $cfg/usr/share/severian ]]; then
        if out=$(SEVCONF_SHARE=$cfg/usr/share/severian \
                 SEVCONF_SKEL=$cfg/etc/skel \
                 SEVCONF_ROOT=$cfg \
                 SEVCONF_SYSFILE=$work/system.toml \
                 HOME=$work/home "$sevconf" verify-defaults 2>&1); then
            ok "the defaults render the files we ship"
        else
            sed 's/^/  /' <<<"$out" >&2
            die "a shipped file no longer matches what the defaults render"
        fi
    fi
    if out=$("$ROOT/scripts/known-defaults.sh" check 2>&1); then
        ok "every default we ship is known, and no setting got lost"
    else
        printf '%s\n' "$out" >&2
        die "run scripts/known-defaults.sh, or fill in 'renamed'"
    fi

    # 6. installing the set must not stop to ask a question. zathura-pdf-mupdf
    #    pulled tesseract, whose "tessdata" has 128 providers; pacman then asks
    #    which one — and so would pacstrap, in the middle of our own installer,
    #    where it looks like a freeze. Name and ownership checks cannot see this.
    #
    #    No network and no root: we borrow this machine's already-synced
    #    databases, drop our freshly built repo in beside them, and resolve
    #    against an EMPTY local database — which is what pacstrap faces, so a
    #    provider question hidden behind an already-installed package still
    #    shows up here.
    local cfg=$work/pacman.conf dbp=$work/db resolved
    rm -rf "$dbp"; mkdir -p "$dbp/sync" "$dbp/local"
    if ! compgen -G '/var/lib/pacman/sync/*.db' >/dev/null; then
        note "no synced pacman databases on this machine – install test skipped"
        return 0
    fi
    cp /var/lib/pacman/sync/*.db "$dbp/sync/" 2>/dev/null
    cp "$REPO/severian.db.tar.zst" "$dbp/sync/severian.db" ||
        die "no repo database in $REPO – ./build.sh repo"
    # Drop any [severian] this machine already has: ours is the freshly built
    # one and it is unsigned, while the installed system's section demands a
    # signature. Two sections of the same name also make pacman refuse the
    # second one as "already registered".
    awk '/^[[:space:]]*\[severian\]/ { skip = 1; next }
         /^[[:space:]]*\[/           { skip = 0 }
         !skip' /etc/pacman.conf > "$cfg"
    printf '\n[severian]\nSigLevel = Never\nServer = file://%s\n' "$REPO" >> "$cfg"
    # the whole set the installer can pacstrap, every optional path included
    resolved=$(pacman --config "$cfg" --dbpath "$dbp" -Sp \
                   base linux linux-firmware amd-ucode intel-ucode \
                   sudo nano vim man-db btrfs-progs cryptsetup grub \
                   severian-keyring severian-desktop severian-installer \
                   </dev/null 2>&1 || true)   # pacman exits nonzero on a bad set:
                                              # we want to read it, not die here
    if grep -qiE 'providers? available' <<<"$resolved"; then
        grep -iE -B1 -A3 'providers? available' <<<"$resolved" | sed 's/^/  /' >&2
        die "installing this set asks a question – pacstrap would stop there too"
    fi
    if grep -qiE '^error|cannot resolve|target not found' <<<"$resolved"; then
        grep -iE '^error|cannot resolve|target not found' <<<"$resolved" | sed 's/^/  /' >&2
        die "the install set does not resolve"
    fi
    ok "the install set resolves and asks nothing ($(grep -c . <<<"$resolved") packages)"
}

iso() {
    step "Preparing the ISO profile"
    [[ -f $REPO/severian.db.tar.zst ]] || die "no repo yet – ./build.sh repo"
    rm -rf "$PROFILE"
    cp -a "$ROOT/iso" "$PROFILE"
    if grep -q '^iso_version=' "$PROFILE/profiledef.sh"; then
        sed -i "s/^iso_version=.*/iso_version=\"$VERSION\"/" "$PROFILE/profiledef.sh"
    else
        printf 'iso_version="%s"\n' "$VERSION" >> "$PROFILE/profiledef.sh"
    fi
    # Live system: the repo is copied onto the medium so sevinstall can install from it
    install -d "$PROFILE/airootfs/opt/severian/repo"
    cp -a "$REPO"/. "$PROFILE/airootfs/opt/severian/repo/"
    cp "$ROOT/iso/pacman.conf" "$PROFILE/airootfs/etc/pacman.conf"
    printf '\n[severian]\nSigLevel = Optional TrustAll\nServer = file:///opt/severian/repo\n' >> "$PROFILE/airootfs/etc/pacman.conf"
    # Build time: mkarchiso installs from the repo on this machine
    printf '\n[severian]\nSigLevel = Never\nServer = file://%s\n' "$REPO" >> "$PROFILE/pacman.conf"
    ok "profile in $PROFILE"

    step "Building the ISO (sudo)"
    sudo rm -rf "$WORK"
    sudo rm -f /var/cache/pacman/pkg/severian-*   # stale copies with the same version
    mkdir -p "$OUT"
    local st
    set +e
    sudo mkarchiso -v -w "$WORK" -o "$OUT" "$PROFILE" 2>&1 | tee "$BUILD/iso.log" \
        | grep --line-buffered -E '^\[mkarchiso\] (INFO: (Installing|Creating)|ERROR|WARNING)'
    st=${PIPESTATUS[0]}
    set -e
    (( st == 0 )) || die "mkarchiso failed – see $BUILD/iso.log"
    sudo chown -R "$(id -u):$(id -g)" "$OUT"

    local iso=$OUT/severianos-$VERSION-x86_64.iso
    [[ -f $iso ]] || die "expected $iso – check iso_name in iso/profiledef.sh"
    ( cd "$OUT" && sha256sum "${iso##*/}" > "${iso##*/}.sha256" && b2sum "${iso##*/}" > "${iso##*/}.b2" )
    [[ -n $GPG_KEY ]] && gpg --batch --yes --local-user "$GPG_KEY" --detach-sign "$iso"
    ok "${iso##*/}  ($(du -h "$iso" | cut -f1))"
    note "test it: scripts/vm.sh live   ·   install test: scripts/vm.sh install"
}

# A build that stops halfway leaves new packages next to the old database.
# Uploaded like that, the checksums no longer fit and every new installation
# fails, which happened once: signing one package failed, and publish went
# ahead because it only looked for the database's own signature.
_consistent() {
    local p f want got bad=0 listed
    listed=$(bsdtar -xOf "$REPO/severian.db.tar.zst" '*/desc' | awk '
        /^%FILENAME%$/  { getline f }
        /^%SHA256SUM%$/ { getline s; print f "\t" s }')
    [[ -n $listed ]] || die "the repo database lists no packages – ./build.sh repo"
    for p in "$REPO"/*.pkg.tar.zst; do
        f=${p##*/}
        want=$(awk -F'\t' -v f="$f" '$1 == f { print $2 }' <<< "$listed")
        got=$(sha256sum "$p" | cut -d' ' -f1)
        if [[ -z $want ]]; then note "$f is not in the database"; bad=1
        elif [[ $want != "$got" ]]; then note "$f is not the file the database describes"; bad=1; fi
        if [[ -n $GPG_KEY && ! -s $p.sig ]]; then note "$f is not signed"; bad=1; fi
    done
    while IFS=$'\t' read -r f _; do
        [[ -f $REPO/$f ]] || { note "$f is in the database but was not built"; bad=1; }
    done <<< "$listed"
    (( bad == 0 )) || die "the last build did not finish, so nothing was uploaded – ./build.sh packages && ./build.sh repo"
    ok "packages, signatures and database belong together"
}

publish() {
    verify
    step "Publishing the repo to github.com/$PUBLISH_REPO (release $PUBLISH_TAG)"
    command -v gh >/dev/null || die "github-cli missing – sudo pacman -S github-cli"
    [[ -n ${PUBLISH_REPO:-} && -n ${PUBLISH_TAG:-} ]] || die "set PUBLISH_REPO and PUBLISH_TAG in config.sh"
    [[ -f $REPO/severian.db.tar.zst ]] || die "no repo yet – ./build.sh packages && ./build.sh repo"
    if [[ -n $GPG_KEY ]]; then
        [[ -f $REPO/severian.db.tar.zst.sig ]] || die "repo is not signed – rebuild with GPG_KEY set"
    else
        note "publishing UNSIGNED packages"
    fi
    _consistent
    gh repo view "$PUBLISH_REPO" >/dev/null 2>&1 || die "github.com/$PUBLISH_REPO does not exist – create it first (public)"

    # GitHub release assets cannot be symlinks, and pacman asks for "severian.db":
    # upload real files under the names pacman expects.
    local stage=$BUILD/publish f
    rm -rf "$stage"; mkdir -p "$stage"
    cp "$REPO"/*.pkg.tar.zst "$stage/"
    if compgen -G "$REPO/*.pkg.tar.zst.sig" >/dev/null; then cp "$REPO"/*.pkg.tar.zst.sig "$stage/"; fi
    cp "$REPO/severian.db.tar.zst"    "$stage/severian.db"
    cp "$REPO/severian.files.tar.zst" "$stage/severian.files"
    if [[ -f $REPO/severian.db.tar.zst.sig ]];    then cp "$REPO/severian.db.tar.zst.sig"    "$stage/severian.db.sig"; fi
    if [[ -f $REPO/severian.files.tar.zst.sig ]]; then cp "$REPO/severian.files.tar.zst.sig" "$stage/severian.files.sig"; fi

    if ! gh release view "$PUBLISH_TAG" -R "$PUBLISH_REPO" >/dev/null 2>&1; then
        gh release create "$PUBLISH_TAG" -R "$PUBLISH_REPO" --title "SeverianOS packages ($PUBLISH_TAG)" \
            --notes "Binary package repository for SeverianOS, used by pacman. Signed with 614E5176E3257EA92972F3D41CC2187B6745B29E." >/dev/null
        ok "release $PUBLISH_TAG created"
    fi
    gh release upload "$PUBLISH_TAG" "$stage"/* -R "$PUBLISH_REPO" --clobber
    ok "$(find "$stage" -type f | wc -l) files uploaded"

    # remove assets that are no longer part of the repo (old package versions)
    local keep; keep=$(find "$stage" -type f -printf '%f\n')
    while read -r f; do
        [[ -z $f ]] && continue
        grep -qxF -- "$f" <<< "$keep" && continue
        gh release delete-asset "$PUBLISH_TAG" "$f" -R "$PUBLISH_REPO" -y >/dev/null && note "removed old $f"
    done < <(gh release view "$PUBLISH_TAG" -R "$PUBLISH_REPO" --json assets -q '.assets[].name')

    local url="https://github.com/$PUBLISH_REPO/releases/download/$PUBLISH_TAG"
    # GitHub goes on serving the previous database for a minute or two after
    # an upload. pacman then finds "nothing to do", however many y it gets,
    # and it looks as if the update had not worked.
    local want got i
    want=$(sha256sum "$stage/severian.db" | cut -d' ' -f1)
    note "waiting until GitHub serves the new database…"
    for (( i = 0; i < 40; i++ )); do
        got=$(curl -fsSL --max-time 20 "$url/severian.db" 2>/dev/null | sha256sum | cut -d' ' -f1 || true)
        [[ $got == "$want" ]] && break
        sleep 10
    done
    if [[ $got == "$want" ]]; then
        ok "repo online: $url"
        note "to install it here now: sudo pacman -Syu"
    else
        note "uploaded, but GitHub still serves the old database – give it a few minutes before sudo pacman -Syyu"
    fi
    [[ $REPO_URL == "$url" ]] || note "set REPO_URL=\"$url\" in config.sh, then rebuild (./build.sh all)"
}

# Check that every file reached the GitHub release, complete and with the right size.
verify_release() {
    local tag=$1 repo=$2 listing f name want try
    local -a bad
    shift 2
    for try in 1 2 3 4 5 6; do
        bad=()
        listing=$(gh release view "$tag" -R "$repo" --json assets \
            --jq '.assets[] | [.name, .size, .state] | @tsv') || listing=""
        for f in "$@"; do
            name=${f##*/}
            want=$(stat -c %s "$f")
            if ! grep -Fxq "$name"$'\t'"$want"$'\tuploaded' <<<"$listing"; then
                bad+=("$name")
            fi
        done
        if ((${#bad[@]} == 0)); then
            ok "all $# files verified in release $tag"
            return 0
        fi
        if ((try < 6)); then
            note "waiting for GitHub: ${bad[*]}"
            sleep 10
        fi
    done
    die "release $tag is incomplete: ${bad[*]}"
}

release() {
    local tag=v$VERSION iso=$OUT/severianos-$VERSION-x86_64.iso repo notes f
    step "Release SeverianOS $VERSION"
    command -v gh >/dev/null || die "github-cli missing – sudo pacman -S github-cli"
    [[ -f $iso ]] || die "no $iso – run ./build.sh iso first"
    for f in "$iso.sha256" "$iso.b2"; do [[ -f $f ]] || die "missing $f"; done
    if [[ -n $GPG_KEY ]]; then [[ -f $iso.sig ]] || die "missing $iso.sig – rebuild the ISO with GPG_KEY set"; fi
    [[ -z $(git -C "$ROOT" status --porcelain) ]] || die "uncommitted changes – commit first"
    grep -q "^## $VERSION — [0-9]" "$ROOT/CHANGELOG.md" || die "CHANGELOG.md needs a heading '## $VERSION — YYYY-MM-DD'"
    repo=$(cd "$ROOT" && gh repo view --json nameWithOwner -q .nameWithOwner) || die "cannot find the GitHub repo of $ROOT"

    if git -C "$ROOT" rev-parse "$tag" >/dev/null 2>&1; then
        note "tag $tag exists"
    else
        git -C "$ROOT" tag -a "$tag" -m "SeverianOS $VERSION"
        ok "tag $tag created"
    fi
    git -C "$ROOT" push -q origin "$tag"
    ok "tag pushed"

    notes=$BUILD/release-notes.md
    mkdir -p "$BUILD"
    {
        awk -v v="$VERSION" '$0 ~ "^## "v" " {on=1; next} /^## / && on {exit} on' "$ROOT/CHANGELOG.md"
        echo
        echo "### Verify the download"
        echo '```'
        echo "sha256sum -c severianos-$VERSION-x86_64.iso.sha256"
        if [[ -n $GPG_KEY ]]; then
            echo "curl -LO https://raw.githubusercontent.com/$repo/v$VERSION/packages/severian-keyring/files/usr/share/pacman/keyrings/severian.gpg"
            echo "gpg --import severian.gpg"
            echo "gpg --verify severianos-$VERSION-x86_64.iso.sig"
        fi
        echo '```'
        if [[ -n $GPG_KEY ]]; then echo "Signed with \`$GPG_KEY\` (SeverianOS Build Key)."; fi
    } > "$notes"

    local assets=("$iso" "$iso.sha256" "$iso.b2")
    if [[ -f $iso.sig ]]; then assets+=("$iso.sig"); fi
    if gh release view "$tag" -R "$repo" >/dev/null 2>&1; then
        gh release upload "$tag" "${assets[@]}" -R "$repo" --clobber
        ok "files updated in the existing release $tag"
    else
        gh release create "$tag" "${assets[@]}" -R "$repo" --draft \
            --title "SeverianOS $VERSION" --notes-file "$notes" >/dev/null
        ok "DRAFT release $tag created in $repo"
    fi
    verify_release "$tag" "$repo" "${assets[@]}"
    note "review it on GitHub, then press 'Publish release'"
}

case ${1:-all} in
    check)    check ;;
    packages) packages ;;
    repo)     repo ;;
    verify)   verify ;;
    iso)      iso ;;
    all)      check; packages; repo; verify; iso ;;
    publish)  publish ;;
    clean)    sudo rm -rf "$BUILD"; ok "build/ removed" ;;
    release)  release ;;
    *)        sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'; exit 1 ;;
esac
