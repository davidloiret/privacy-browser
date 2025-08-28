#!/bin/bash
# Privacy Browser - Source Update Script
# Updates Privacy Browser and Chromium source code from remote repositories

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Configuration
PRIVACY_BROWSER_ROOT="/Users/dlo/code/privacy-browser"
CHROMIUM_SRC="$PRIVACY_BROWSER_ROOT/chromium/src"

# Default options
VERBOSE=false
APPLY_PATCHES=true

# Usage function
usage() {
    echo -e "${CYAN}Privacy Browser Source Update Script${NC}"
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  -v, --verbose         Verbose output"
    echo "  -n, --no-patches      Don't apply privacy patches after update"
    echo "  -h, --help            Show this help message"
    echo ""
    echo "This script updates:"
    echo "  • Privacy Browser repository (patches, scripts, docs)"
    echo "  • Chromium source code via gclient sync"
    echo "  • Re-applies privacy patches to maintain functionality"
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -v|--verbose)
            VERBOSE=true
            shift
            ;;
        -n|--no-patches)
            APPLY_PATCHES=false
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo -e "${RED}Unknown option: $1${NC}"
            usage
            exit 1
            ;;
    esac
done

# Logging function
log() {
    local level=$1
    shift
    local message="$@"
    local timestamp=$(date '+%Y-%m-%d %H:%M:%S')
    
    case $level in
        "INFO")
            echo -e "${GREEN}[INFO]${NC} ${timestamp} - $message"
            ;;
        "WARN")
            echo -e "${YELLOW}[WARN]${NC} ${timestamp} - $message"
            ;;
        "ERROR")
            echo -e "${RED}[ERROR]${NC} ${timestamp} - $message"
            ;;
        "DEBUG")
            if [ "$VERBOSE" = true ]; then
                echo -e "${BLUE}[DEBUG]${NC} ${timestamp} - $message"
            fi
            ;;
    esac
}

# Check system requirements
check_requirements() {
    log "INFO" "Checking system requirements..."
    
    # Check if we're in the right directory
    if [ ! -d "$PRIVACY_BROWSER_ROOT" ]; then
        log "ERROR" "Privacy Browser root directory not found: $PRIVACY_BROWSER_ROOT"
        exit 1
    fi
    
    # Check for required tools
    local required_tools=("git" "gclient")
    for tool in "${required_tools[@]}"; do
        if ! command -v $tool &> /dev/null; then
            log "ERROR" "Required tool not found: $tool"
            exit 1
        fi
    done
    
    log "INFO" "System requirements check passed"
}

# Update Privacy Browser repository
update_privacy_browser_repo() {
    log "INFO" "Updating Privacy Browser repository..."
    cd "$PRIVACY_BROWSER_ROOT"
    
    if [ -d ".git" ]; then
        log "INFO" "Fetching latest changes from remote..."
        git fetch origin
        
        local current_branch=$(git rev-parse --abbrev-ref HEAD)
        local local_commit=$(git rev-parse HEAD)
        local remote_commit=$(git rev-parse origin/$current_branch 2>/dev/null || echo "")
        
        if [ "$remote_commit" != "" ] && [ "$local_commit" != "$remote_commit" ]; then
            log "INFO" "Found remote changes, pulling updates..."
            
            # Show what will be updated
            if [ "$VERBOSE" = true ]; then
                log "DEBUG" "Changes to be pulled:"
                git log --oneline $local_commit..$remote_commit
            fi
            
            git pull origin $current_branch
            log "INFO" "Privacy Browser repository updated successfully"
            
            # Show summary of changes
            local update_count=$(git rev-list --count $local_commit..$remote_commit)
            log "INFO" "Applied $update_count new commits"
        else
            log "INFO" "Privacy Browser repository is already up to date"
        fi
    else
        log "WARN" "Privacy Browser directory is not a git repository"
        return 1
    fi
}

# Update Chromium source
update_chromium_source() {
    log "INFO" "Updating Chromium source code..."
    
    if [ ! -d "$CHROMIUM_SRC" ]; then
        log "ERROR" "Chromium source directory not found: $CHROMIUM_SRC"
        return 1
    fi
    
    cd "$PRIVACY_BROWSER_ROOT/chromium"
    
    if [ -f ".gclient" ]; then
        log "INFO" "Running gclient sync to update Chromium..."
        
        # Show current Chromium version
        if [ -f "src/chrome/VERSION" ] && [ "$VERBOSE" = true ]; then
            local current_version=$(cat src/chrome/VERSION | head -4 | tr '\n' '.' | sed 's/.$//')
            log "DEBUG" "Current Chromium version: $current_version"
        fi
        
        # Sync with progress indication
        if [ "$VERBOSE" = true ]; then
            gclient sync --nohooks --no-history --verbose
        else
            gclient sync --nohooks --no-history
        fi
        
        log "INFO" "Chromium source updated successfully"
        
        # Run hooks to update build dependencies
        log "INFO" "Updating build dependencies..."
        if gclient runhooks; then
            log "INFO" "Build dependencies updated successfully"
        else
            log "WARN" "Some build dependency updates failed, but continuing..."
        fi
        
        # Show new Chromium version
        if [ -f "src/chrome/VERSION" ]; then
            local new_version=$(cat src/chrome/VERSION | head -4 | tr '\n' '.' | sed 's/.$//')
            log "INFO" "Updated to Chromium version: $new_version"
        fi
    else
        log "ERROR" "Chromium directory is not a gclient workspace"
        return 1
    fi
}

# Apply privacy patches
apply_privacy_patches() {
    if [ "$APPLY_PATCHES" = false ]; then
        log "INFO" "Skipping privacy patches as requested"
        return 0
    fi
    
    log "INFO" "Re-applying privacy patches..."
    cd "$CHROMIUM_SRC"
    
    # Apply telemetry removal patch to MetricsService
    local metrics_file="components/metrics/metrics_service.cc"
    if [ -f "$metrics_file" ]; then
        log "DEBUG" "Checking if telemetry patch is already applied..."
        if ! grep -q "Privacy Browser: Disable all metrics collection" "$metrics_file"; then
            log "INFO" "Applying telemetry removal patch to MetricsService..."
            
            # Create backup
            cp "$metrics_file" "$metrics_file.backup"
            
            # Apply the patch
            sed -i '' 's/void MetricsService::Start() {/void MetricsService::Start() {\
  \/\/ Privacy Browser: Disable all metrics collection\
  LOG(INFO) << "Privacy Browser: UMA metrics collection disabled";\
  return;\
/' "$metrics_file"
            
            log "INFO" "Telemetry patch applied successfully"
        else
            log "INFO" "Telemetry patch already applied"
        fi
    else
        log "WARN" "MetricsService file not found, skipping telemetry patch"
    fi
    
    # Copy custom privacy patches
    local patches_dir="$PRIVACY_BROWSER_ROOT/patches"
    if [ -d "$patches_dir" ]; then
        log "INFO" "Copying custom privacy service files..."
        
        # Create privacy directory if it doesn't exist
        mkdir -p "chrome/browser/privacy"
        
        # Copy privacy settings service
        for file in privacy_settings_service.h privacy_settings_service.cc ad_block_service.h ad_block_service.cc filter_list_manager.h filter_list_manager.cc; do
            if [ -f "$patches_dir/$file" ]; then
                cp "$patches_dir/$file" "chrome/browser/privacy/"
                log "DEBUG" "Copied $file"
            fi
        done
        
        log "INFO" "Privacy patches applied successfully"
    else
        log "WARN" "Patches directory not found: $patches_dir"
    fi
}

# Show update summary
show_summary() {
    echo ""
    echo -e "${CYAN}=================================${NC}"
    echo -e "${CYAN}Source Update Summary${NC}"
    echo -e "${CYAN}=================================${NC}"
    echo -e "Privacy Browser Repo: ${GREEN}Updated${NC}"
    echo -e "Chromium Source: ${GREEN}Updated${NC}"
    echo -e "Privacy Patches: ${GREEN}Applied${NC}"
    echo ""
    echo -e "${YELLOW}Next Steps:${NC}"
    echo "  1. Review changes with: git log --oneline -10"
    echo "  2. Build browser with: ./scripts/build_and_launch.sh"
    echo "  3. Or build clean with: ./scripts/build_and_launch.sh -c"
    echo ""
}

# Main execution
main() {
    echo -e "${CYAN}Privacy Browser Source Update${NC}"
    echo -e "${CYAN}============================${NC}"
    echo ""
    
    local start_time=$(date +%s)
    
    check_requirements
    
    if update_privacy_browser_repo && update_chromium_source; then
        apply_privacy_patches
        
        local end_time=$(date +%s)
        local duration=$((end_time - start_time))
        local minutes=$((duration / 60))
        local seconds=$((duration % 60))
        
        log "INFO" "Source update completed in ${minutes}m ${seconds}s"
        show_summary
    else
        log "ERROR" "Source update failed"
        exit 1
    fi
}

# Handle script interruption
trap 'log "WARN" "Update interrupted"; exit 130' INT TERM

# Run main function
main "$@"