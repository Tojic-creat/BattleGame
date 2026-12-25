#!/usr/bin/env bash
set -euo pipefail
die(){ printf '%s\n' "$*" >&2; exit 1; }
root=$(git rev-parse --show-toplevel) || die "Запустите из клона BattleGame."
cd "$root"
url=$(git remote get-url --push origin)
case "${url%.git}" in
 https://github.com/Tojic-creat/BattleGame|git@github.com:Tojic-creat/BattleGame) ;;
 *) die "Проверьте адрес origin. Ожидается Tojic-creat/BattleGame." ;;
esac
branch=$(git symbolic-ref --quiet --short HEAD) || die "Сначала переключитесь на рабочую ветку."
[[ "$branch" == team/?* ]] || die "Нужна рабочая ветка team/имя-задачи."
[[ ! -e "$(git rev-parse --git-path MERGE_HEAD)" ]] || die "Сначала завершите слияние."
confirm(){ local reply; read -r -p "$1 Введите yes для подтверждения. " reply; [[ "$reply" == yes ]] || die "Отменено."; }
case "${1:-}" in
 commit)
 [[ -n "${2:-}" && $# == 2 ]] || die 'Пример: bash ../battle.sh commit "Обновить инструкцию сборки"'
 git diff --cached --quiet && die "Нет подготовленных изменений. Используйте git add."
 if git diff --cached --name-only --diff-filter=ACMRT | grep -Ei '(^|/)(build[^/]*|\.env[^/]*|\.ssh)(/|$)|\.(log|exe|dll|o|obj|pem|key)$'; then
 die "В индексе найдены сборочные или потенциально закрытые файлы. Проверьте git status."
 fi
 git var GIT_AUTHOR_IDENT
 git diff --cached --stat
 git diff --cached --name-status
 printf 'Ветка %s. Сообщение %s\n' "$branch" "$2"
 confirm "Создать локальный коммит?"
 git commit -m "$2"
 ;;
 push)
 git rev-parse --verify HEAD >/dev/null || die "Нет коммитов."
 git fetch origin
 if git show-ref --verify --quiet "refs/remotes/origin/$branch"; then
 base="origin/$branch"
 git merge-base --is-ancestor "$base" HEAD || die "В удалённой ветке есть другие изменения. Сверьте историю."
 elif base=$(git symbolic-ref -q --short refs/remotes/origin/HEAD); then :
 else base=""; fi
 printf 'GitHub Tojic-creat/BattleGame → %s\n' "$branch"
 if [[ -n "$base" ]]; then git log --oneline "$base..HEAD"; else git log --oneline HEAD; fi
 git status --short
 git push --dry-run origin "HEAD:refs/heads/$branch"
 confirm "Отправить все локальные коммиты ветки? Файлы вне коммитов не отправятся."
 git push -u origin "HEAD:refs/heads/$branch"
 ;;
 *) die 'Режимы: commit "Описание изменения" или push' ;;
esac
