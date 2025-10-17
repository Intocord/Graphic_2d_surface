#!/bin/bash

# 脚本：apply_patches_force.sh
# 功能：批量应用 git format-patch 生成的补丁，冲突时保留冲突并继续

# 颜色定义，用于输出显示
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # 恢复默认颜色

# 日志函数
log_info() { echo -e "${GREEN}[INFO]${NC} $1"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }
log_error() { echo -e "${RED}[ERROR]${NC} $1"; }
log_debug() { echo -e "${BLUE}[DEBUG]${NC} $1"; }

# 显示脚本使用说明
show_usage() {
    echo "用法: $0 [选项]"
    echo "选项:"
    echo "  -d, --dir DIR     指定包含补丁文件的目录 (默认: 'patch')"
    echo "  -h, --help        显示此帮助信息"
    echo ""
    echo "此脚本会尝试应用指定目录下的所有 .patch 文件。"
    echo "对于由 git format-patch 生成的补丁，会优先尝试使用 'git am' 以保留提交信息。"
    echo "如果应用过程中发生冲突，会使用 'git apply --reject' 强制应用补丁中不冲突的部分，并将冲突内容存入 .rej 文件。"
}

# 默认的补丁目录
PATCH_DIR="patch"

# 处理命令行参数
while [[ $# -gt 0 ]]; do
    case $1 in
        -d|--dir)
            PATCH_DIR="$2"
            shift 2
            ;;
        -h|--help)
            show_usage
            exit 0
            ;;
        *)
            log_error "未知参数: $1"
            show_usage
            exit 1
            ;;
    esac
done

# 检查当前目录是否为 Git 仓库
if ! git rev-parse --git-dir > /dev/null 2>&1; then
    log_error "当前目录不是一个 Git 仓库！"
    exit 1
fi

# 检查补丁目录是否存在
if [[ ! -d "$PATCH_DIR" ]]; then
    log_error "补丁目录 '$PATCH_DIR' 不存在！"
    exit 1
fi

# 获取补丁文件列表，并按数字顺序排序（假设文件名为数字开头，如 0001-xxx.patch）
# 使用 sort -V 进行自然排序，能正确处理前导零的数字序列
patch_files=($(find "$PATCH_DIR" -maxdepth 1 -name "*.patch" -type f | sort -V))

# 检查是否找到了补丁文件
if [[ ${#patch_files[@]} -eq 0 ]]; then
    log_error "在目录 '$PATCH_DIR' 中未找到任何 .patch 文件！"
    exit 1
fi

log_info "在目录 '$PATCH_DIR' 中找到 ${#patch_files[@]} 个补丁文件。"

# 初始化计数器
total_patches=${#patch_files[@]}
applied_successfully=0
applied_with_conflicts=0
failed_to_apply=0

# 创建日志文件
log_file="patch_application_$(date +%Y%m%d_%H%M%S).log"
{
    echo "===== 补丁应用日志 - 开始时间: $(date) ====="
    echo "补丁目录: $PATCH_DIR"
    echo "补丁文件总数: $total_patches"
    echo "=============================================="
} >> "$log_file"

log_info "开始应用补丁... (详细日志见: $log_file)"

# 循环处理每个补丁文件
for ((i = 0; i < total_patches; i++)); do
    patch_file="${patch_files[$i]}"
    patch_filename=$(basename "$patch_file")
    current_patch=$((i + 1))

    log_info "处理进度: $current_patch/$total_patches - $patch_filename"
    echo "[$current_patch/$total_patches] 处理补丁: $patch_filename" >> "$log_file"

    # 首先尝试使用 `git am` 应用补丁（保留提交信息）
    if git am --keep-cr "$patch_file" 2>/dev/null; then
        log_info "✅ 补丁 '$patch_filename' 通过 'git am' 应用成功。"
        echo "  状态: 通过 'git am' 成功应用" >> "$log_file"
        ((applied_successfully++))
    else
        # 如果 `git am` 失败（通常是因为冲突），则中止当前的 am 过程
        git am --abort 2>/dev/null

        # 使用 `git apply --reject` 强制应用补丁:cite[3]:cite[7]
        # --reject 选项会应用补丁中不冲突的部分，冲突的部分则存入 .rej 文件:cite[7]
        if git apply --reject "$patch_file" 2>&1 | tee -a "$log_file"; then
            log_warn "⚠️  补丁 '$patch_filename' 通过 'git apply --reject' 应用，但存在冲突。"
            echo "  状态: 通过 'git apply --reject' 应用，存在冲突" >> "$log_file"
            
            # 记录产生的 .rej 文件
            conflict_files=$(find . -name "*.rej" -newer "$log_file" 2>/dev/null || true)
            if [[ -n "$conflict_files" ]]; then
                {
                    echo "  冲突报告 (.rej 文件):"
                    echo "$conflict_files" | while read -r rej_file; do
                        echo "    - $rej_file"
                    done
                } >> "$log_file"
                log_warn "   冲突已写入 .rej 文件。"
            else
                echo "  注意: 虽已应用，但未检测到新生成的 .rej 冲突文件。" >> "$log_file"
            fi
            
            ((applied_with_conflicts++))
        else
            log_error "❌ 补丁 '$patch_filename' 应用失败。"
            echo "  状态: 应用失败" >> "$log_file"
            ((failed_to_apply++))
            # 如果 git apply 也失败，可以选择跳过此补丁继续下一个
        fi
    fi
    echo "----------------------------------------" >> "$log_file"
done

# 生成最终报告
{
    echo "=============================================="
    echo "补丁应用最终报告:"
    echo "  成功应用 (无冲突): $applied_successfully"
    echo "  应用但有冲突   : $applied_with_conflicts"
    echo "  应用失败       : $failed_to_apply"
    echo "  总处理补丁数   : $total_patches"
    echo "=============================================="
} | tee -a "$log_file"

log_info "处理完成！详细日志已保存至: $log_file"

# 最后，提示用户如何处理冲突
if [[ $applied_with_conflicts -gt 0 ]]; then
    log_warn "有 $applied_with_conflicts 个补丁应用时存在冲突。"
    log_warn "请检查项目目录中的 .rej 文件，手动解决冲突后："
    log_warn "  1. 编辑对应的源文件，根据 .rej 文件内容解决冲突:cite[3]"
    log_warn "  2. 使用 'git add <解决冲突的文件>' 标记已解决"
    log_warn "  3. 如果希望保留原始补丁的提交信息，你可能需要手动创建提交:cite[1]"
fi
