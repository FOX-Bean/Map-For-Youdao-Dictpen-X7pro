<template>
  <div class="container">
    <div v-if="isLocating" class="loading-mask">
      <div class="loading-spinner"></div>
      <text class="loading-text">{{ locateMsg }}</text>
    </div>

    <div
      class="map-area"
      @touchstart="onTouchStart"
      @touchmove="onTouchMove"
      @touchend="onTouchEnd"
      @touchcancel="onTouchEnd"
    >
      <div class="tile-wrapper">
        <image
          v-for="t in tiles"
          :key="t.key"
          class="tile"
          :src="t.src"
          :style="'position:absolute;left:' + t.x + 'px;top:' + t.y + 'px;width:256px;height:256px;'"
        />
      </div>
    </div>

    <div class="crosshair-h"></div>
    <div class="crosshair-v"></div>

    <div class="hud-panel">
      <text class="hud-text">经度：{{ displayLon.toFixed(4) }}</text>
      <text class="hud-text" style="margin-top: 4px;">纬度：{{ displayLat.toFixed(4) }}</text>
    </div>

    <div class="side-ctrl">
      <div class="ctrl-btn" @click="changeZoom(1)">
        <div class="icon-plus"><div class="icon-plus-h"></div><div class="icon-plus-v"></div></div>
      </div>
      <div class="ctrl-btn" @click="changeZoom(-1)">
        <div class="icon-minus"></div>
      </div>
      <div class="ctrl-btn action-btn" @click="locateMe">
        <text class="ctrl-text">定位</text>
      </div>
      <div class="ctrl-btn action-btn" @click="openSettings">
        <text class="ctrl-text">设置</text>
      </div>
    </div>

    <div v-if="settingsOpen" class="settings-mask" @touchstart.stop @touchmove.stop></div>
    
    <div v-if="settingsOpen" class="settings-panel">
      <div class="settings-header">
        <text class="settings-title">地图配置</text>
        <div class="settings-done-btn" @click="closeSettings">
          <text class="settings-done-text">保存并关闭</text>
        </div>
      </div>

      <div class="settings-content">
        <div class="setting-row">
          <text class="group-label">底图样式</text>
          <div class="opt-group">
            <div class="opt-btn" :class="mapStyle === 8 ? 'active' : ''" @click="setStyle(8)">
              <text class="opt-text">标准</text>
            </div>
            <div class="opt-btn" :class="mapStyle === 6 ? 'active' : ''" @click="setStyle(6)">
              <text class="opt-text">卫星</text>
            </div>
          </div>
        </div>

        <div class="setting-row" style="margin-top: 12px;">
          <text class="group-label">拖动倍率</text>
          <text class="speed-display">当前 {{ moveSpeed.toFixed(1) }}x</text>
        </div>
        
        <div class="speed-group">
          <div 
            v-for="spd in speedList" 
            :key="spd" 
            class="speed-btn" 
            :class="moveSpeed === spd ? 'active' : ''" 
            @click="setSpeed(spd)"
          >
            <text class="speed-text">{{ spd.toFixed(1) }}</text>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script>
const TILE_SIZE = 256;
const DEFAULT_LAT = 39.9042;
const DEFAULT_LON = 116.4074;
const DEFAULT_ZOOM = 15;
const MIN_ZOOM = 3;
const MAX_ZOOM = 18;

function tileUrl(z, x, y, style) {
  const sd = ((x + y) % 4) + 1;
  const host = (style === 6) ? ('webst0' + sd + '.is.autonavi.com') : ('webrd0' + sd + '.is.autonavi.com');
  return 'https://' + host + '/appmaptile?lang=zh_cn&size=1&scale=1&style=' + style + '&x=' + x + '&y=' + y + '&z=' + z;
}

function lon2tileF(lon, z) { return (lon + 180) / 360 * Math.pow(2, z); }
function lat2tileF(lat, z) {
  const r = lat * Math.PI / 180;
  return (1 - Math.log(Math.tan(r) + 1 / Math.cos(r)) / Math.PI) / 2 * Math.pow(2, z);
}
function tile2lon(x, z) { return x / Math.pow(2, z) * 360 - 180; }
function tile2lat(y, z) {
  const n = Math.PI - 2 * Math.PI * y / Math.pow(2, z);
  return 180 / Math.PI * Math.atan(0.5 * (Math.exp(n) - Math.exp(-n)));
}

function getTouches(e) {
  if (!e) return [];
  let t = [];
  if (e.touches && e.touches.length) t = e.touches;
  else if (e.changedTouches && e.changedTouches.length) t = e.changedTouches;
  else if (e.nativeEvent && e.nativeEvent.touches) t = e.nativeEvent.touches;
  else if (e.data && e.data.touches) t = e.data.touches;
  const arr = [];
  for (let i = 0; i < t.length; i++) arr.push(t[i]);
  return arr;
}

function getPoint(t) {
  if (!t) return { x: 0, y: 0 };
  let x = t.pageX != null ? t.pageX : (t.x != null ? t.x : (t.clientX != null ? t.clientX : 0));
  let y = t.pageY != null ? t.pageY : (t.y != null ? t.y : (t.clientY != null ? t.clientY : 0));
  return { x, y };
}

export default {
  data() {
    return {
      centerLat: DEFAULT_LAT,
      centerLon: DEFAULT_LON,
      displayLat: DEFAULT_LAT,
      displayLon: DEFAULT_LON,
      zoom: DEFAULT_ZOOM,
      mapStyle: 8,
      tiles: [],
      viewW: 936,
      viewH: 280,
      
      isLocating: true,
      locateMsg: '正在定位...',
      settingsOpen: false,
      moveSpeed: 1.0,
      speedList: [0.5, 0.8, 1.0, 1.5, 2.0, 3.0],
      
      _startX: 0,
      _startY: 0,
      _isDragging: false,
      _isPinching: false,
      _lastTouchDist: 0,
      _throttleTimer: null,
    }
  },

  async mounted() {
    this.detectSize();
    await this.startupLocate();
  },

  beforeUnmount() {
    if (this._throttleTimer) {
      clearTimeout(this._throttleTimer);
      this._throttleTimer = null;
    }
  },

  methods: {
    detectSize() {
      let w = 936, h = 280;
      try {
        if (typeof $falcon !== 'undefined' && $falcon.env) {
          w = $falcon.env.deviceWidth || w;
          h = $falcon.env.deviceHeight || h;
        }
      } catch (e) {}
      this.viewW = w;
      this.viewH = h;
    },

    async startupLocate() {
      this.isLocating = true;
      this.locateMsg = '正在获取位置...';
      
      try {
        const reqPromise = $falcon.jsapi.http.request({
          url: 'https://ip9.com.cn/get',
          method: 'GET',
          timeout: 3000
        });

        const timeoutPromise = new Promise((_, reject) => {
          setTimeout(() => reject(new Error('timeout')), 3500);
        });

        const res = await Promise.race([reqPromise, timeoutPromise]);
        
        let raw = res;
        if (res && res.data !== undefined) raw = res.data;
        if (typeof raw === 'string') try { raw = JSON.parse(raw); } catch(e) {}
        if (raw && raw.result && typeof raw.result === 'string') try { raw = JSON.parse(raw.result); } catch(e) {}

        let lat = null, lon = null;
        if (raw && raw.ret === 200 && raw.data && raw.data.lat && raw.data.lng) {
          lat = Number(raw.data.lat);
          lon = Number(raw.data.lng);
        } else if (raw && raw.data && raw.data.lat && raw.data.lng) {
          lat = Number(raw.data.lat);
          lon = Number(raw.data.lng);
        }

        if (lat !== null && lon !== null) {
          this.centerLat = lat;
          this.centerLon = lon;
          this.displayLat = lat;
          this.displayLon = lon;
        }
      } catch (e) {
        console.error(e);
      }

      this.zoom = DEFAULT_ZOOM;
      this.updateTiles();
      this.isLocating = false;
    },

    async locateMe() {
      if (this.isLocating) return;
      await this.startupLocate();
    },

    changeZoom(delta) {
      let newZoom = this.zoom + delta;
      if (newZoom < MIN_ZOOM) newZoom = MIN_ZOOM;
      if (newZoom > MAX_ZOOM) newZoom = MAX_ZOOM;
      if (newZoom !== this.zoom) {
        this.zoom = newZoom;
        this.updateTiles();
      }
    },

    setSpeed(val) {
      this.moveSpeed = val;
    },

    openSettings() { this.settingsOpen = true; },
    closeSettings() { this.settingsOpen = false; },
    setStyle(s) {
      if (this.mapStyle !== s) {
        this.mapStyle = s;
        this.updateTiles();
      }
    },

    onTouchStart(e) {
      const touches = getTouches(e);
      if (touches.length >= 2) {
        this._isPinching = true;
        this._isDragging = false;
        const p0 = getPoint(touches[0]);
        const p1 = getPoint(touches[1]);
        this._lastTouchDist = Math.sqrt(Math.pow(p0.x - p1.x, 2) + Math.pow(p0.y - p1.y, 2));
      } else if (touches.length === 1) {
        this._isDragging = true;
        this._isPinching = false;
        const p = getPoint(touches[0]);
        this._startX = p.x;
        this._startY = p.y;
      }
    },

    onTouchMove(e) {
      const touches = getTouches(e);

      if (this._isPinching && touches.length >= 2) {
        const p0 = getPoint(touches[0]);
        const p1 = getPoint(touches[1]);
        const dist = Math.sqrt(Math.pow(p0.x - p1.x, 2) + Math.pow(p0.y - p1.y, 2));
        
        if (this._lastTouchDist > 0 && dist > 0) {
          const ratio = dist / this._lastTouchDist;
          if (ratio > 1.15 || ratio < 0.85) {
            const delta = ratio > 1 ? 1 : -1;
            let newZoom = Math.max(MIN_ZOOM, Math.min(MAX_ZOOM, this.zoom + delta));
            if (newZoom !== this.zoom) {
              this.zoom = newZoom;
              this._lastTouchDist = dist;
              this.updateTiles();
            }
          }
        }
        return;
      }

      if (this._isDragging && touches.length === 1) {
        const p = getPoint(touches[0]);
        
        const dx = (p.x - this._startX) * this.moveSpeed;
        const dy = (p.y - this._startY) * this.moveSpeed;

        const z = this.zoom;
        const cxF = lon2tileF(this.centerLon, z) - dx / TILE_SIZE;
        const cyF = lat2tileF(this.centerLat, z) - dy / TILE_SIZE;
        
        this.centerLon = tile2lon(cxF, z);
        this.centerLat = tile2lat(cyF, z);
        
        this.displayLon = this.centerLon;
        this.displayLat = this.centerLat;

        this._startX = p.x;
        this._startY = p.y;

        if (!this._throttleTimer) {
          this._throttleTimer = setTimeout(() => {
            this.updateTiles();
            this._throttleTimer = null;
          }, 30);
        }
      }
    },

    onTouchEnd(e) {
      if (this._isPinching) {
        this._isPinching = false;
        this._lastTouchDist = 0;
        return;
      }
      if (this._isDragging) {
        this._isDragging = false;
        if (this._throttleTimer) {
          clearTimeout(this._throttleTimer);
          this._throttleTimer = null;
        }
        this.updateTiles();
      }
    },

    updateTiles() {
      const z = this.zoom;
      const style = this.mapStyle;
      const zPow = Math.pow(2, z);
      const W = this.viewW, H = this.viewH;

      const cxF = lon2tileF(this.centerLon, z);
      const cyF = lat2tileF(this.centerLat, z);
      
      const anchorX = Math.floor(cxF);
      const anchorY = Math.floor(cyF);

      const anchorPx = W / 2 - (cxF - anchorX) * TILE_SIZE;
      const anchorPy = H / 2 - (cyF - anchorY) * TILE_SIZE;

      const kMinX = Math.floor(-anchorPx / TILE_SIZE);
      const kMaxX = Math.ceil((W - anchorPx) / TILE_SIZE) - 1;
      const kMinY = Math.floor(-anchorPy / TILE_SIZE);
      const kMaxY = Math.ceil((H - anchorPy) / TILE_SIZE) - 1;

      const newTiles = [];
      for (let kx = kMinX; kx <= kMaxX; kx++) {
        for (let ky = kMinY; ky <= kMaxY; ky++) {
          const x = anchorX + kx;
          const y = anchorY + ky;
          if (y < 0 || y >= zPow) continue;

          const xx = ((x % zPow) + zPow) % zPow;
          if (xx < 0 || xx >= zPow) continue;

          const key = 's' + style + '_' + z + '_' + x + '_' + y;
          const px = Math.round(anchorPx + kx * TILE_SIZE);
          const py = Math.round(anchorPy + ky * TILE_SIZE);

          newTiles.push({
            key,
            x: px,
            y: py,
            src: tileUrl(z, xx, y, style)
          });
        }
      }
      this.tiles = newTiles;
    }
  }
}
</script>

<style>
.container {
  position: absolute; left: 0px; top: 0px; width: 100%; height: 100%;
  background-color: #121212;
}

.loading-mask {
  position: absolute; left: 0; top: 0; width: 100%; height: 100%;
  background-color: #121212; z-index: 9999;
  display: flex; flex-direction: column; align-items: center; justify-content: center;
}

/* 修复了导致编译失败的 animation 简写，改为拆分属性 */
.loading-spinner {
  width: 36px;
  height: 36px;
  border-radius: 50%;
  border-width: 3px;
  border-style: solid;
  border-color: #3b82f6 #333333 #333333 #333333;
  animation-name: spin;
  animation-duration: 0.8s;
  animation-timing-function: linear;
  animation-iteration-count: infinite;
  margin-bottom: 20px;
}

@keyframes spin {
  from {
    transform: rotate(0deg);
  }
  to {
    transform: rotate(360deg);
  }
}

.loading-text { color: #e5e7eb; font-size: 24px; font-weight: 500; letter-spacing: 1px; }

.map-area {
  position: absolute; left: 0px; top: 0px; width: 100%; height: 100%;
  overflow: hidden; background-color: #121212; z-index: 1;
}
.tile-wrapper { position: absolute; left: 0; top: 0; width: 100%; height: 100%; }

.crosshair-h {
  position: absolute; left: 50%; top: 50%; width: 24px; height: 2px;
  margin-left: -12px; margin-top: -1px; background-color: #ef4444; z-index: 50; pointer-events: none;
}
.crosshair-v {
  position: absolute; left: 50%; top: 50%; width: 2px; height: 24px;
  margin-left: -1px; margin-top: -12px; background-color: #ef4444; z-index: 50; pointer-events: none;
}

.hud-panel {
  position: absolute; left: 16px; top: 16px; z-index: 100; pointer-events: none;
  background-color: rgba(30, 30, 30, 0.9); border-radius: 12px;
  padding: 12px 18px; display: flex; flex-direction: column;
  border-width: 1px; border-style: solid; border-color: rgba(255, 255, 255, 0.1);
}
.hud-text { color: #f3f4f6; font-size: 24px; font-family: monospace; }

.side-ctrl {
  position: absolute; right: 16px; bottom: 16px; width: 56px; z-index: 200;
  display: flex; flex-direction: column; align-items: center;
}
.ctrl-btn {
  width: 56px; height: 56px; background-color: rgba(30, 30, 30, 0.9);
  border-radius: 14px; border-width: 1px; border-style: solid; border-color: rgba(255, 255, 255, 0.1);
  display: flex; flex-direction: column; align-items: center; justify-content: center;
  margin-top: 10px;
}
.ctrl-btn:active { background-color: rgba(55, 65, 81, 0.9); }
.action-btn { height: 48px; }
.ctrl-text { color: #e5e7eb; font-size: 24px; font-weight: 600; }

.icon-plus { position: relative; width: 20px; height: 20px; }
.icon-plus-h { position: absolute; left: 0; top: 9px; width: 20px; height: 2px; background-color: #e5e7eb; border-radius: 1px; }
.icon-plus-v { position: absolute; left: 9px; top: 0; width: 2px; height: 20px; background-color: #e5e7eb; border-radius: 1px; }
.icon-minus { width: 20px; height: 2px; background-color: #e5e7eb; border-radius: 1px; }

.settings-mask {
  position: absolute; left: 0; top: 0; width: 100%; height: 100%;
  background-color: rgba(0, 0, 0, 0.6); z-index: 1000;
}

.settings-panel {
  position: absolute; left: 50%; top: 50%;
  width: 640px; height: 230px;
  margin-left: -320px; margin-top: -115px;
  background-color: #1f2937; border-radius: 20px;
  border-width: 1px; border-style: solid; border-color: #374151;
  z-index: 1001; display: flex; flex-direction: column;
}

.settings-header {
  width: 100%; height: 52px;
  display: flex; flex-direction: row; align-items: center; justify-content: space-between;
  padding-left: 24px; padding-right: 24px; box-sizing: border-box;
  border-bottom-width: 1px; border-bottom-style: solid; border-bottom-color: #374151;
}
.settings-title { color: #f9fafb; font-size: 26px; font-weight: bold; }
.settings-done-btn { background-color: #3b82f6; padding: 6px 18px; border-radius: 8px; }
.settings-done-btn:active { background-color: #2563eb; }
.settings-done-text { color: #ffffff; font-size: 24px; font-weight: 600; }

.settings-content {
  flex: 1; padding: 16px 24px;
  display: flex; flex-direction: column; justify-content: center;
}
.setting-row {
  display: flex; flex-direction: row; align-items: center; justify-content: space-between;
}
.group-label { color: #9ca3af; font-size: 24px; font-weight: 500; }
.speed-display { color: #60a5fa; font-size: 24px; font-weight: bold; font-family: monospace; }

.opt-group { display: flex; flex-direction: row; }
.opt-btn {
  height: 44px; padding: 0 24px; background-color: #374151; border-radius: 8px;
  display: flex; align-items: center; justify-content: center; margin-left: 12px;
  border-width: 1px; border-style: solid; border-color: transparent;
}
.opt-btn:active { background-color: #4b5563; }
.opt-btn.active { background-color: #3b82f6; border-color: #60a5fa; }
.opt-text { color: #e5e7eb; font-size: 24px; font-weight: 500; }
.opt-btn.active .opt-text { color: #ffffff; font-weight: bold; }

.speed-group {
  display: flex; flex-direction: row; margin-top: 12px; justify-content: space-between;
}
.speed-btn {
  flex: 1; height: 44px; background-color: #374151; border-radius: 8px;
  display: flex; align-items: center; justify-content: center;
  margin-right: 12px; border-width: 1px; border-style: solid; border-color: transparent;
}
.speed-btn:last-child { margin-right: 0; }
.speed-btn:active { background-color: #4b5563; }
.speed-btn.active { background-color: #3b82f6; border-color: #60a5fa; }
.speed-text { color: #e5e7eb; font-size: 24px; font-weight: 500; }
.speed-btn.active .speed-text { color: #ffffff; font-weight: bold; }
</style>