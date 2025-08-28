#!/bin/bash
# Privacy Browser - Progress Monitor

set -e

# Colors
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${GREEN}Privacy Browser - Setup Progress${NC}"
echo "================================"
echo ""

# Check Chromium download progress
echo -e "${BLUE}📥 Chromium Source Download${NC}"
if [ -d "chromium" ]; then
    cd chromium
    DOWNLOAD_SIZE=$(du -sh . 2>/dev/null | cut -f1 || echo "0B")
    echo "  Current size: $DOWNLOAD_SIZE"
    
    # Expected final size is about 55GB
    if [ -d "src" ]; then
        echo -e "  Status: ${GREEN}✅ Download Complete${NC}"
        
        # Check if build tools are ready
        cd src
        if command -v gn >/dev/null 2>&1; then
            echo -e "  Build tools: ${GREEN}✅ Ready${NC}"
        else
            echo -e "  Build tools: ${YELLOW}⚠️  Needs setup${NC}"
        fi
        
    else
        echo -e "  Status: ${YELLOW}🔄 Downloading... (Est. 55GB total)${NC}"
        
        # Rough percentage based on size (very approximate)
        SIZE_NUM=$(echo $DOWNLOAD_SIZE | sed 's/[^0-9.]*//g')
        SIZE_UNIT=$(echo $DOWNLOAD_SIZE | sed 's/[0-9.]*//g')
        
        if [[ $SIZE_UNIT == *"G"* ]]; then
            PERCENT=$(echo "scale=0; $SIZE_NUM * 100 / 55" | bc 2>/dev/null || echo "0")
            echo "  Progress: ~${PERCENT}% complete"
        fi
    fi
    cd ..
else
    echo -e "  Status: ${YELLOW}📋 Not started${NC}"
fi

echo ""

# Check project structure
echo -e "${BLUE}📁 Project Structure${NC}"
for dir in patches filters scripts docs; do
    if [ -d "$dir" ]; then
        echo -e "  $dir/: ${GREEN}✅${NC}"
    else
        echo -e "  $dir/: ${YELLOW}❌${NC}"
    fi
done

echo ""

# Check key files
echo -e "${BLUE}📄 Key Files${NC}"
FILES=("README.md" "QUICKSTART.md" "scripts/configure_build.sh" "scripts/analyze_telemetry.sh")
for file in "${FILES[@]}"; do
    if [ -f "$file" ]; then
        echo -e "  $file: ${GREEN}✅${NC}"
    else
        echo -e "  $file: ${YELLOW}❌${NC}"
    fi
done

echo ""

# Next steps
echo -e "${BLUE}🚀 Next Steps${NC}"
if [ -d "chromium/src" ]; then
    echo "1. Run privacy analysis: ./scripts/analyze_telemetry.sh"
    echo "2. Configure build: ./scripts/configure_build.sh"  
    echo "3. Start building: cd chromium/src && autoninja -C out/Privacy chrome"
else
    echo "1. Wait for Chromium download to complete"
    echo "2. Monitor progress: watch -n 30 ./scripts/monitor_progress.sh"
    echo "3. Read documentation while waiting"
fi

echo ""

# System requirements check
echo -e "${BLUE}💻 System Check${NC}"
FREE_SPACE=$(df -h . | awk 'NR==2 {print $4}')
echo "  Free disk space: $FREE_SPACE"

TOTAL_MEM=$(sysctl -n hw.memsize 2>/dev/null | awk '{print int($1/1024/1024/1024)"GB"}' || echo "Unknown")
echo "  Total memory: $TOTAL_MEM"

if command -v python3 >/dev/null 2>&1; then
    PYTHON_VERSION=$(python3 --version | cut -d' ' -f2)
    echo -e "  Python 3: ${GREEN}✅ $PYTHON_VERSION${NC}"
else
    echo -e "  Python 3: ${YELLOW}❌ Not found${NC}"
fi

echo ""
echo -e "${YELLOW}Tip: Run 'watch -n 30 ./scripts/monitor_progress.sh' to monitor continuously${NC}"