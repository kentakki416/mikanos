#!/bin/bash
# git-clone-mikanos-days/ を再生成する:
# mikanos リポジトリの全 osbook_day* タグを、読み取り用の worktree として展開する。
# 前提: ../mikanos が clone 済みであること。
set -eu
cd "$(dirname "$0")/.."
mkdir -p git-clone-mikanos-days
for t in $(git -C mikanos tag -l 'osbook_day*'); do
  [ -d "git-clone-mikanos-days/$t" ] || git -C mikanos worktree add --detach "$PWD/git-clone-mikanos-days/$t" "$t"
done
echo "done: $(ls git-clone-mikanos-days | wc -l) days 展開済み"
