(function(){
  "use strict";

  var $ = function(sel, root){ return (root || document).querySelector(sel); };
  var esc = function(s){
    return String(s).replace(/[&<>"']/g, function(c){
      return {"&":"&amp;","<":"&lt;",">":"&gt;","\"":"&quot;","'":"&#39;"}[c];
    });
  };

  var repeatSvg = function(extra){
    return '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">' +
      '<path d="M17 3l3 3-3 3"/><path d="M20 6H8a4 4 0 0 0-4 4v1"/>' +
      '<path d="M7 21l-3-3 3-3"/><path d="M4 18h12a4 4 0 0 0 4-4v-1"/>' + extra + '</svg>';
  };
  var SVG_REPEAT_ALL = repeatSvg("");
  var SVG_REPEAT_ONE = repeatSvg('<path d="M11.5 9.5l2-1v6"/><path d="M10.5 15h3"/>');
  var SVG_REPEAT_OFF = repeatSvg('<path d="M5 5l14 14"/>');

  /* ---------------- 演示数据 ---------------- */
  var TITLES = [
    "中华民谣","雾中山河","长夜灯影","城南旧事","夏末电台","海岸公路",
    "雪落无声","归途列车","蓝色房间","纸上月亮","夜航星图","旧唱片店",
    "风过麦田","三月邮差","山城细雨","灯塔与鲸","素色黎明","琥珀时光",
    "慢速列车","湖畔来信","无人的街","星河渡口","玻璃汽水","白噪声",
    "黄昏记事","引路灯","蝉声与少年","远方有海","落雨车站","微光城市",
    "空港午夜","第七个夏天","弧形月台","荒原客栈","光的褶皱","未完成的歌"
  ];
  var SPARE = ["新绿","午后三点","远山微光","空白磁带","浮岛","街角的风","夏日终曲","灯下山水"];
  /* 子文件夹：演示目录的递归索引 */
  var SUBS = ["", "", "精选\\", "现场\\", "合辑\\"];

  /* 播放列表聚合目录：每个播放列表挂若干目录，目录递归索引进列表 */
  var PLAYLIST_SEED = [
    { id:"pl-a", name:"华语民谣", dirs:["C:\\Users\\admin\\Music\\民谣"] },
    { id:"pl-b", name:"电子夜行", dirs:["D:\\netuser\\music\\EDM","E:\\Drop\\House"] },
    { id:"pl-c", name:"深夜爵士", dirs:["C:\\Users\\admin\\Music\\Jazz\\Blue Night"] }
  ];

  var state = {
    playlists: [],
    tracks: [],
    pageSize: 12,
    page: 1,
    query: "",
    plFilter: null,
    currentId: null,
    selectedIndex: null,
    loadedId: null,
    playing: false,
    progress: 0,
    volume: 70,
    lastVolume: 70,
    shuffle: false,
    repeat: "all",
    view: "list",
    spareIndex: 0
  };

  var FORMATS = ["wav","mp3","flac"];
  var RATES = {"wav":"44.1 kHz","mp3":"44.1 kHz","flac":"48 kHz"};

  /* ---------------- 歌词库（LYM：上传即接管，存于应用数据目录，与用户原文件解耦） ----------------
     demo 用 localStorage 模拟应用数据目录下的歌词库文件夹；每条记录 = 库内一个歌词文件副本 */
  var LYRICS_KEY = "vuque-lyrics-lib-v1";
  var lyricsLib = [];  /* { path: 库内路径, songTitle: 关联歌曲, content: 歌词原文, added: 上传时间 } */

  function loadLyricsLib(){
    try { lyricsLib = JSON.parse(localStorage.getItem(LYRICS_KEY) || "[]") || []; }
    catch (err) { lyricsLib = []; }
    if (!Array.isArray(lyricsLib)) lyricsLib = [];
  }
  function saveLyricsLib(){
    try { localStorage.setItem(LYRICS_KEY, JSON.stringify(lyricsLib)); } catch (err) { /* 隐私模式等场景 */ }
  }
  /* 曲目与歌词的关联以歌曲名为键：重复上传即替换（LYM-5），同一文件可复用于多首歌（LYM-6） */
  function lyricEntryFor(t){
    for (var i = 0; i < lyricsLib.length; i++){
      if (lyricsLib[i].songTitle === t.title) return lyricsLib[i];
    }
    return null;
  }
  function trackByTitle(title){
    for (var i = 0; i < state.tracks.length; i++){
      if (state.tracks[i].title === title) return state.tracks[i];
    }
    return null;
  }
  function nowStamp(){
    var d = new Date();
    function p(n){ return String(n).padStart(2, "0"); }
    return d.getFullYear() + "-" + p(d.getMonth() + 1) + "-" + p(d.getDate()) + " " + p(d.getHours()) + ":" + p(d.getMinutes());
  }

  function makeTrack(id, title, plId, dirId, dirPath, i){
    var fmt = FORMATS[i % 3];
    var duration = 196 + (i * 41) % 128;
    var kbps = fmt === "wav" ? 1411 : (fmt === "flac" ? 900 : 320);
    var size = Math.round(duration * kbps * 1000 / 8 / 1024 / 1024 * 10) / 10;
    var hue = (i * 37 + 250) % 360;
    return {
      id: id,
      title: title,
      playlistId: plId,
      dirId: dirId,
      filePath: dirPath + title + "." + fmt,
      dirPath: dirPath,
      format: fmt.toUpperCase(),
      sampleRate: RATES[fmt],
      duration: duration,
      sizeMB: size,
      added: "2026-11-" + String(3 + i % 24).padStart(2, "0") + " 20:" + String(10 + i % 45).padStart(2, "0"),
      hue: hue
    };
  }

  function buildLibrary(){
    state.playlists = PLAYLIST_SEED.map(function(p){
      return { id: p.id, name: p.name, dirs: p.dirs.map(function(path, di){
        return { id: p.id + "-d" + di, path: path };
      })};
    });
    state.tracks = [];
    var gi = 0;
    var per = Math.floor(TITLES.length / state.playlists.length);
    state.playlists.forEach(function(p, pi){
      for (var k = 0; k < per; k++){
        var dir = p.dirs[k % p.dirs.length];
        var sub = SUBS[(k + pi) % SUBS.length];
        var dirPath = sub ? dir.path + sub : dir.path;
        state.tracks.push(makeTrack("t" + gi, TITLES[pi * per + k], p.id, dir.id, dirPath, gi));
        gi++;
      }
    });
  }

  function trackById(id){
    for (var i = 0; i < state.tracks.length; i++){
      if (state.tracks[i].id === id) return state.tracks[i];
    }
    return null;
  }
  function currentTrack(){
    return trackById(state.currentId);
  }
  function playlistById(id){
    for (var i = 0; i < state.playlists.length; i++){
      if (state.playlists[i].id === id) return state.playlists[i];
    }
    return null;
  }
  function currentPl(){
    return state.plFilter ? playlistById(state.plFilter) : null;
  }
  function countInPlaylist(plId){
    var n = 0;
    state.tracks.forEach(function(t){ if (t.playlistId === plId) n++; });
    return n;
  }

  function filteredTracks(){
    var q = state.query.trim().toLowerCase();
    return state.tracks.filter(function(t){
      if (state.plFilter && t.playlistId !== state.plFilter) return false;
      if (!q) return true;
      return t.title.toLowerCase().indexOf(q) > -1 || t.dirPath.toLowerCase().indexOf(q) > -1;
    });
  }

  function fmtTime(sec){
    sec = Math.max(0, Math.floor(sec));
    var m = Math.floor(sec / 60), s = sec % 60;
    return String(m).padStart(2, "0") + ":" + String(s).padStart(2, "0");
  }

  /* ---------------- 渲染 ---------------- */
  var ICO_ALL = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round"><path d="M4 6h16M4 12h16M4 18h10"/></svg>';
  var ICO_PL = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M9 17.5V6.2a1 1 0 0 1 .8-1l8-1.7a1 1 0 0 1 1.2 1v10.5"/><circle cx="6.5" cy="17.5" r="2.5"/><circle cx="16.5" cy="15" r="2.5"/></svg>';
  var ICO_PLUS = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"><path d="M12 5v14M5 12h14"/></svg>';
  var ICO_X = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"><path d="M6 6l12 12M18 6L6 18"/></svg>';
  var ICO_PENCIL = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M4 20l1-4L16.5 4.5a2.1 2.1 0 0 1 3 3L8 19l-4 1Z"/><path d="M14.5 6.5l3 3"/></svg>';
  var SVG_PLAY = '<svg viewBox="0 0 24 24" fill="currentColor"><path d="M8.5 5.8v12.4a1 1 0 0 0 1.53.85l9.6-6.2a1 1 0 0 0 0-1.7l-9.6-6.2a1 1 0 0 0-1.53.85Z"/></svg>';
  var SVG_PAUSE = '<svg viewBox="0 0 24 24" fill="currentColor"><rect x="7.5" y="5.5" width="3.4" height="13" rx="1.2"/><rect x="13.1" y="5.5" width="3.4" height="13" rx="1.2"/></svg>';

  function renderPlaylists(){
    var list = $("#playlistList");
    $("#plCountBadge").textContent = String(state.playlists.length);

    var html = "";
    /* 「全部歌曲」固定入口 */
    html += '<li><button type="button" class="pl-item' + (state.plFilter === null ? " is-active" : "") + '" data-pl="" aria-pressed="' + (state.plFilter === null) + '">' +
      '<span class="pl-ico" aria-hidden="true">' + ICO_ALL + '</span>' +
      '<span class="pl-text"><span class="pl-name">全部歌曲</span><span class="pl-count">' + state.tracks.length + ' 首</span></span>' +
      '</button></li>';

    html += state.playlists.map(function(p){
      var active = state.plFilter === p.id;
      var htmlP = '<li>' +
        '<button type="button" class="pl-item' + (active ? " is-active" : "") + '" data-pl="' + p.id + '" aria-pressed="' + active + '">' +
          '<span class="pl-ico" aria-hidden="true">' + ICO_PL + '</span>' +
          '<span class="pl-text"><span class="pl-name">' + esc(p.name) + '</span><span class="pl-count">' + countInPlaylist(p.id) + ' 首 · ' + p.dirs.length + ' 目录</span></span>' +
          '<span class="pl-rename" data-rename-pl="' + p.id + '" role="button" tabindex="0" aria-label="重命名播放列表 ' + esc(p.name) + '">' + ICO_PENCIL + '</span>' +
          '<span class="pl-remove" data-remove-pl="' + p.id + '" role="button" tabindex="0" aria-label="移除播放列表 ' + esc(p.name) + '">' + ICO_X + '</span>' +
        '</button>';
      if (active){
        htmlP += '<div class="pl-dirs">' +
          p.dirs.map(function(d){
            return '<div class="pl-dir"><code title="' + esc(d.path) + '">' + esc(d.path) + '</code>' +
              '<span class="pl-dir-remove" data-remove-dir="' + d.id + '" data-pl="' + p.id + '" role="button" tabindex="0" aria-label="移除目录 ' + esc(d.path) + '">' + ICO_X + '</span></div>';
          }).join("") +
          '<button type="button" class="pl-add-dir" data-add-dir="' + p.id + '">' + ICO_PLUS + '添加目录（递归索引）</button>' +
        '</div>';
      }
      htmlP += '</li>';
      return htmlP;
    }).join("");

    list.innerHTML = html;
  }

  function rowHTML(t, index){
    var isCurrent = t.id === state.currentId;
    var isPlaying = isCurrent && state.playing;
    var isSelected = t.id === state.selectedIndex;
    return '<tr class="' + (isPlaying ? "is-playing " : "") + (isSelected ? "is-selected " : "") + (isCurrent ? "is-current" : "") + '" data-id="' + t.id + '" tabindex="0" aria-selected="' + isSelected + '">' +
      '<td class="col-index">' +
        '<span class="play-glyph" data-play="' + t.id + '" role="button" tabindex="-1" aria-label="播放 ' + esc(t.title) + '">' + SVG_PLAY + '</span>' +
        '<span class="idx">' + String(index).padStart(2, "0") + '</span>' +
        '<span class="eq' + (isPlaying ? " is-live" : "") + '" aria-hidden="true"><i></i><i></i><i></i><i></i></span>' +
      '</td>' +
      '<td><div class="t-title">' + esc(t.title) + '</div><div class="t-sub"><span class="fmt">' + t.format + '</span><span>' + t.sampleRate + '</span></div></td>' +
      '<td class="col-dir"><code title="' + esc(t.dirPath) + '">' + esc(t.dirPath) + '</code></td>' +
      '<td class="col-time"><span class="time">' + fmtTime(t.duration) + '</span></td>' +
    '</tr>';
  }

  function updatePageSize(){
    var card = $("#tableCard");
    if (!card || card.clientHeight <= 0) return;
    var head = card.querySelector("thead");
    var headerH = head ? head.offsetHeight : 40;
    var size = Math.max(12, Math.floor((card.clientHeight - headerH) / 44));
    size = Math.min(size, 200);
    if (size === state.pageSize) return;
    var first = (state.page - 1) * state.pageSize;
    state.pageSize = size;
    state.page = Math.floor(first / size) + 1;
  }

  function renderTable(){
    updatePageSize();
    var list = filteredTracks();
    var pages = Math.max(1, Math.ceil(list.length / state.pageSize));
    if (state.page > pages) state.page = pages;
    var start = (state.page - 1) * state.pageSize;
    var slice = list.slice(start, start + state.pageSize);

    $("#trackBody").innerHTML = slice.map(function(t, i){ return rowHTML(t, start + i + 1); }).join("");

    var pl = currentPl();
    var emptyTitle = "没有找到匹配的歌曲";
    var emptyHint = "换个关键词，或清除当前筛选。";
    var showClear = true;
    if (state.playlists.length === 0){
      emptyTitle = "还没有播放列表";
      emptyHint = "点击左下角「新建播放列表」，再为它添加目录，音乐文件会递归索引进来。";
      showClear = false;
    } else if (state.plFilter && pl && pl.dirs.length === 0){
      emptyTitle = "这个播放列表还是空的";
      emptyHint = "点击左侧播放列表下方的「添加目录」，其中的音乐会递归索引到这里。";
      showClear = false;
    }

    var hasData = slice.length > 0;
    $("#tableCard").hidden = !hasData;
    $("#emptyState").hidden = hasData;
    if (!hasData){
      $("#emptyTitle").textContent = emptyTitle;
      $("#emptyHint").textContent = emptyHint;
      $("#clearFilterBtn").hidden = !showClear;
    }
    $("#pager").hidden = list.length === 0;

    var from = list.length === 0 ? 0 : start + 1;
    var to = start + slice.length;
    $("#pagerInfo").innerHTML = list.length === 0
      ? ""
      : '显示 <b>' + from + "–" + to + '</b> / 共 <b>' + list.length + '</b> 首 · 每页 ' + state.pageSize + ' 首';

    $("#trackChip").textContent = (state.plFilter ? countInPlaylist(state.plFilter) : state.tracks.length) + " 首";
    updateViewTitle();
    renderPages(pages, list.length);
  }

  function visiblePages(page, pages){
    if (pages <= 7){
      var all = [];
      for (var p = 1; p <= pages; p++) all.push(p);
      return all;
    }
    if (page <= 4) return [1, 2, 3, 4, 5, pages];
    if (page >= pages - 3) return [1, pages - 4, pages - 3, pages - 2, pages - 1, pages];
    return [1, page - 1, page, page + 1, pages];
  }

  function renderPages(pages, total){
    var box = $("#pages");
    var html = "";
    html += '<button class="page-btn" data-page="prev" type="button" aria-label="上一页"' + (state.page === 1 ? " disabled" : "") + '>‹</button>';
    var list = visiblePages(state.page, pages);
    var last = 0;
    list.forEach(function(p){
      if (last && p - last > 1) html += '<span class="page-ellipsis" aria-hidden="true">…</span>';
      html += '<button class="page-btn' + (p === state.page ? " is-active" : "") + '" data-page="' + p + '" type="button" aria-label="第 ' + p + ' 页" aria-current="' + (p === state.page ? "page" : "false") + '">' + p + '</button>';
      last = p;
    });
    html += '<button class="page-btn" data-page="next" type="button" aria-label="下一页"' + (state.page === pages ? " disabled" : "") + '>›</button>';
    box.innerHTML = html;
    box.dataset.total = total;
  }

  function renderPlayer(){
    var t = currentTrack();
    var art = $("#npArt");
    art.classList.toggle("is-playing", !!(t && state.playing));
    art.classList.toggle("is-paused", !!(t && !state.playing));
    art.classList.toggle("is-interactive", !!t);
    $("#npCoverPlay").innerHTML = state.playing ? SVG_PAUSE : SVG_PLAY;
    if (t){
      art.style.setProperty("--c1", "hsl(" + t.hue + " 78% 62%)");
      art.style.setProperty("--c2", "hsl(" + ((t.hue + 48) % 360) + " 70% 34%)");
      $("#npTitle").textContent = t.title;
      $("#npTitle").setAttribute("title", t.title);
      $("#npDir").textContent = t.dirPath;
      $("#npFormat").textContent = t.format + " · " + t.sampleRate;
    } else {
      $("#npTitle").textContent = "未选择歌曲";
      $("#npTitle").removeAttribute("title");
      $("#npDir").textContent = "—";
      $("#npFormat").textContent = "—";
    }

    /* 三态：正在播放 / 已暂停（暂停在原位）/ 待播放（选中未加载） */
    $("#npState").innerHTML = state.playing
      ? "<i></i>正在播放"
      : (t ? (state.loadedId === t.id ? "<i></i>已暂停" : "<i></i>待播放")
           : "<i></i>未选择");

    var seek = $("#seekInput");
    if (t){
      seek.max = t.duration;
      seek.value = Math.min(state.progress, t.duration);
      seek.style.setProperty("--p", (Math.min(state.progress, t.duration) / t.duration * 100) + "%");
      $("#timeCurrent").textContent = fmtTime(state.progress);
      $("#timeTotal").textContent = fmtTime(t.duration);
    } else {
      seek.value = 0;
      seek.style.setProperty("--p", "0%");
      $("#timeCurrent").textContent = "00:00";
      $("#timeTotal").textContent = "00:00";
    }

    $("#playIcon").innerHTML = state.playing
      ? '<rect x="7.5" y="5.5" width="3.4" height="13" rx="1.2"/><rect x="13.1" y="5.5" width="3.4" height="13" rx="1.2"/>'
      : '<path d="M8.5 5.8v12.4a1 1 0 0 0 1.53.85l9.6-6.2a1 1 0 0 0 0-1.7l-9.6-6.2a1 1 0 0 0-1.53.85Z"/>';
    $("#playBtn").setAttribute("aria-label", state.playing ? "暂停" : "播放");

    $("#shuffleBtn").classList.toggle("is-active", state.shuffle);
    $("#shuffleBtn").setAttribute("aria-pressed", String(state.shuffle));
    var repeatLabel = state.repeat === "all" ? "循环方式：列表循环" : (state.repeat === "one" ? "循环方式：单曲循环" : "循环方式：不循环");
    $("#repeatBtn").innerHTML = state.repeat === "one" ? SVG_REPEAT_ONE : (state.repeat === "off" ? SVG_REPEAT_OFF : SVG_REPEAT_ALL);
    $("#repeatBtn").setAttribute("aria-label", repeatLabel);
    $("#repeatBtn").setAttribute("title", repeatLabel);
    $("#repeatBtn").classList.toggle("is-active", state.repeat !== "off");
  }

  function renderDetail(){
    var t = currentTrack();
    if (!t) return;
    var pl = playlistById(t.playlistId);
    var art = $("#detailArt");
    art.style.setProperty("--c1", "hsl(" + t.hue + " 78% 62%)");
    art.style.setProperty("--c2", "hsl(" + ((t.hue + 48) % 360) + " 70% 34%)");
    art.classList.toggle("is-playing", state.playing);
    art.classList.toggle("is-paused", !state.playing);
    art.classList.add("is-interactive");
    $("#detailCoverPlay").innerHTML = state.playing ? SVG_PAUSE : SVG_PLAY;

    $("#detailTitle").textContent = t.title;
    $("#detailFile").textContent = t.filePath || (t.title + "." + t.format.toLowerCase());
    $("#detailChips").innerHTML =
      '<span class="tag is-accent">' + (state.playing ? "正在播放" : (state.loadedId === t.id ? "已暂停" : "待播放")) + '</span>' +
      '<span class="tag">' + (pl ? esc(pl.name) : "—") + '</span>' +
      '<span class="tag">' + t.format + '</span>' +
      '<span class="tag">' + fmtTime(t.duration) + '</span>' +
      '<span class="tag">本地文件</span>';

    $("#detailFacts").innerHTML =
      '<div><dt>所在目录</dt><dd>' + esc(t.dirPath) + '</dd></div>' +
      '<div><dt>播放列表</dt><dd>' + (pl ? esc(pl.name) : "—") + '</dd></div>' +
      '<div><dt>文件大小</dt><dd>' + t.sizeMB.toFixed(1) + ' MB</dd></div>' +
      '<div><dt>采样率</dt><dd>' + t.sampleRate + '</dd></div>' +
      '<div><dt>添加时间</dt><dd>' + t.added + '</dd></div>';

    var lines = lyricLinesFor(t);
    $("#lyricLines").innerHTML = lines.length
      ? lines.map(function(l){
          return '<span data-t="' + l.t + '">' + esc(l.text) + '</span>';
        }).join("")
      : '<div class="lyrics-none">暂无歌词，点击右上角「上传歌词」添加（.lrc / .txt）</div>';
    highlightLyric();
  }

  function lyricLinesFor(t){
    /* 歌词来自歌词库副本；无歌词返回空，界面显示空状态 */
    var entry = lyricEntryFor(t);
    if (!entry) return [];
    var tagged = [];
    var plain = [];
    entry.content.split(/\r\n|\n|\r/).forEach(function(line){
      var rest = line.trim();
      if (!rest) return;
      /* 剥离行首 LRC 时间标签 [mm:ss.xx]，支持一行多时间戳 */
      var times = [];
      var m;
      while ((m = rest.match(/^\[(\d{1,2}):(\d{2})(?:[.:](\d{1,3}))?\](.*)$/))){
        var sec = parseInt(m[1], 10) * 60 + parseInt(m[2], 10) + (m[3] ? parseFloat("0." + m[3]) : 0);
        times.push(Math.round(sec));
        rest = m[4].trim();
      }
      if (times.length){
        if (rest) times.forEach(function(sec2){ tagged.push({ t: sec2, text: rest }); });
      } else {
        plain.push(rest);
      }
    });
    if (tagged.length) return tagged;
    /* 无时间标签的纯文本：按曲目时长均匀分布 */
    return plain.map(function(text, i, arr){
      return { t: Math.round(t.duration / arr.length * i), text: text };
    });
  }

  function renderLyricsStage(){
    var t = currentTrack();
    if (!t) return;
    var lines = lyricLinesFor(t);
    $("#lyricsStageLines").innerHTML = lines.length
      ? lines.map(function(l){ return '<span data-t="' + l.t + '">' + esc(l.text) + '</span>'; }).join("")
      : '<span class="lyrics-empty">未获取到歌词</span>';
    highlightLyric();
  }

  function highlightLyric(){
    if (state.view !== "detail" && state.view !== "lyrics") return;
    var selectors = state.view === "lyrics" ? ["#lyricsStageLines"] : ["#lyricLines"];
    selectors.forEach(function(sel){
      var spans = $(sel).querySelectorAll("span[data-t]");
      var idx = 0;
      for (var i = 0; i < spans.length; i++){
        if (state.progress + 0.4 >= Number(spans[i].dataset.t)) idx = i;
      }
      for (var j = 0; j < spans.length; j++){
        spans[j].classList.toggle("is-current", j === idx);
      }
    });
  }

  function updateViewTitle(){
    if (state.view === "mgr"){
      $("#viewTitle").textContent = "歌词管理";
      return;
    }
    if (state.view === "lyrics"){
      $("#viewTitle").textContent = "歌词模式";
      return;
    }
    if (state.view === "detail"){
      $("#viewTitle").textContent = "歌曲详情";
      return;
    }
    var pl = currentPl();
    $("#viewTitle").textContent = pl ? pl.name : "全部歌曲";
  }

  function renderAll(){
    renderPlaylists();
    renderTable();
    renderPlayer();
    if (state.view === "detail") renderDetail();
    if (state.view === "lyrics") renderLyricsStage();
    if (state.view === "mgr") renderLyricsMgr();
  }

  /* ---------------- 播放逻辑 ---------------- */
  /* 播放：面板当前曲目与列表选中项都指向它 */
  function playTrackById(id){
    for (var i = 0; i < state.tracks.length; i++){
      if (state.tracks[i].id === id){
        state.currentId = id;
        state.selectedIndex = id;
        state.loadedId = id;
        state.progress = 0;
        state.playing = true;
        syncPlaybackUI();
        return;
      }
    }
  }

  /* 选中只是选中：不打断正在播放的声音，也不抢走播放器面板 */
  function selectTrackById(id){
    if (!trackById(id)) return;
    state.selectedIndex = id;
    if (state.currentId === null){
      /* 还没有任何已载入的曲目（首次点击）：面板预览这一首，等待用户点播放 */
      state.currentId = id;
      state.progress = 0;
      state.playing = false;
      renderPlayer();
    }
    renderTable();
  }

  function togglePlay(){
    /* 播放 / 暂停：作用于面板当前显示的曲目；面板没有内容时播放用户选中的那首 */
    var t = trackById(state.currentId) || trackById(state.selectedIndex);
    if (!t){
      if (state.tracks.length) playTrackById(state.tracks[0].id);
      return;
    }
    if (state.loadedId === t.id){
      /* 同一首曲子只是暂停过：接着播 */
      if (state.progress >= t.duration) state.progress = 0;
      state.playing = !state.playing;
      syncPlaybackUI();
    } else {
      /* 换了一首：从头播放 */
      playTrackById(t.id);
    }
  }

  function syncPlaybackUI(){
    renderPlayer();
    renderTable();
    if (state.view === "detail") renderDetail();
    if (state.view === "lyrics") renderLyricsStage();
  }

  function step(dir){
    var list = filteredTracks();
    if (!list.length) return;
    var pos = -1;
    for (var i = 0; i < list.length; i++){ if (list[i].id === state.currentId) { pos = i; break; } }
    var nextIdx;
    if (state.shuffle){
      nextIdx = Math.floor(Math.random() * list.length);
    } else if (dir > 0){
      nextIdx = (pos + 1) % list.length;
    } else {
      nextIdx = pos <= 0 ? list.length - 1 : pos - 1;
    }
    if (pos < 0) nextIdx = 0;
    playTrackById(list[nextIdx].id);
  }

  function nextTrack(){
    if (!currentTrack()) return;
    if (state.repeat === "one" && !state.shuffle){
      state.progress = 0;
      state.playing = true;
      syncPlaybackUI();
      return;
    }
    step(1);
  }

  function prevTrack(){
    if (!currentTrack()) return;
    if (state.progress > 3){
      state.progress = 0;
      syncPlaybackUI();
      return;
    }
    step(-1);
  }

  var timer = null;
  function tick(){
    if (!state.playing) return;
    var t = currentTrack();
    if (!t) return;
    state.progress = Math.min(t.duration, state.progress + 0.25);
    if (state.progress >= t.duration){
      if (state.repeat === "off"){
        var list = filteredTracks();
        var last = list[list.length - 1];
        if (t.id === last.id){
          state.playing = false;
          state.progress = t.duration;
          syncPlaybackUI();
          return;
        }
      }
      nextTrack();
      return;
    }
    var pct = state.progress / t.duration * 100;
    var seek = $("#seekInput");
    seek.value = state.progress;
    seek.style.setProperty("--p", pct + "%");
    $("#timeCurrent").textContent = fmtTime(state.progress);
    highlightLyric();
  }
  timer = setInterval(tick, 250);

  /* ---------------- 视图切换 ---------------- */
  function setDetailToggle(on){
    var btn = $("#detailBtn");
    btn.classList.toggle("is-on", on);
    btn.setAttribute("aria-pressed", String(on));
    btn.setAttribute("title", on ? "返回歌曲列表" : "查看歌曲详情");
    $("#detailBtnLabel").textContent = on ? "列表" : "详情";
  }

  function syncTopArea(mode){
    var listMode = mode === "list";
    var mgrMode = mode === "mgr";
    var lyricsMode = mode === "lyrics";
    $("#topbar").hidden = !listMode && !mgrMode;
    /* 搜索是歌曲列表的内聚功能，歌词管理视图不显示搜索框 */
    $(".topbar-actions").hidden = mgrMode;
    $("#contextBar").hidden = listMode || mgrMode;
    if (listMode || mgrMode) return;
    $("#contextCrumb").innerHTML = lyricsMode
      ? '歌曲列表 / 歌曲详情 / <b>歌词模式</b>'
      : '歌曲列表 / <b>歌曲详情</b>';
    $("#backBtn").hidden = lyricsMode;
    $("#lyricsModeBtn").hidden = lyricsMode;
    $("#backDetailBtn").hidden = !lyricsMode;
  }

  function showDetail(){
    state.view = "detail";
    $("#listView").hidden = true;
    $("#detailView").hidden = false;
    $("#lyricsView").hidden = true;
    $("#lyricsMgrView").hidden = true;
    $("#content").classList.remove("is-lyrics");
    $("#content").classList.add("is-detail");
    syncTopArea("detail");
    updateViewTitle();
    setDetailToggle(true);
    renderDetail();
    $("#content").scrollTop = 0;
  }

  function showLyrics(){
    state.view = "lyrics";
    $("#listView").hidden = true;
    $("#detailView").hidden = true;
    $("#lyricsView").hidden = false;
    $("#lyricsMgrView").hidden = true;
    $("#content").classList.remove("is-detail");
    $("#content").classList.add("is-lyrics");
    syncTopArea("lyrics");
    updateViewTitle();
    setDetailToggle(true);
    renderLyricsStage();
    $("#content").scrollTop = 0;
  }

  function showList(){
    state.view = "list";
    $("#detailView").hidden = true;
    $("#lyricsView").hidden = true;
    $("#lyricsMgrView").hidden = true;
    $("#listView").hidden = false;
    $("#content").classList.remove("is-detail");
    $("#content").classList.remove("is-lyrics");
    syncTopArea("list");
    updateViewTitle();
    setDetailToggle(false);
    renderTable();
    $("#content").scrollTop = 0;
  }

  /* 歌词管理：侧栏底部按钮进入，集中查看与删除歌词库 */
  function showLyricsMgr(){
    state.view = "mgr";
    $("#listView").hidden = true;
    $("#detailView").hidden = true;
    $("#lyricsView").hidden = true;
    $("#lyricsMgrView").hidden = false;
    $("#content").classList.remove("is-detail");
    $("#content").classList.remove("is-lyrics");
    syncTopArea("mgr");
    updateViewTitle();
    setDetailToggle(false);
    $("#trackChip").textContent = lyricsLib.length + " 条";
    renderLyricsMgr();
    $("#content").scrollTop = 0;
  }

  function renderLyricsMgr(){
    var has = lyricsLib.length > 0;
    $("#lyricsTableCard").hidden = !has;
    $("#lyricsMgrEmpty").hidden = has;
    if (!has) return;
    $("#lyricsMgrBody").innerHTML = lyricsLib.map(function(e, i){
      var alive = !!trackByTitle(e.songTitle);
      return '<tr data-lyric="' + esc(e.path) + '">' +
        '<td class="col-index"><span class="idx">' + String(i + 1).padStart(2, "0") + '</span></td>' +
        '<td><div class="t-title">' + esc(e.songTitle) + '</div><div class="t-sub"><span class="fmt">' + (alive ? "已关联曲目" : "曲目已移除") + '</span></div></td>' +
        '<td class="col-dir"><code title="' + esc(e.path) + '">' + esc(e.path) + '</code></td>' +
        '<td class="col-time"><span class="time">' + esc(e.added) + '</span></td>' +
        '<td class="col-op"><button class="lyr-del" type="button" data-del-lyric="' + esc(e.path) + '">删除</button></td>' +
      '</tr>';
    }).join("");
  }

  /* ---------------- 提示 ---------------- */
  var toastTimer = null;
  function toast(msg){
    $("#toastText").textContent = msg;
    var el = $("#toast");
    el.classList.add("is-show");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(function(){ el.classList.remove("is-show"); }, 2200);
  }

  /* ---------------- 主题（与 Qt ThemeSpec/registry 行为一致） ---------------- */
  /* 注册字典：每主题 = 模式组 + 成套配色（css/themes/ 每主题一份变量文件，取自 rdoc/architecture/colors.md 国色表，中日法俄各 4 套：深浅组各 2），新增主题只加数据不改控件。
     菜单顺序按色相交错排列，相近色不相邻，降低视觉疲劳 */
  var THEMES = [
    { id:"dark-tianqing",  name:"天青", group:"dark",  bg:"#07130c", accent:"#a4c9cc" },
    { id:"dark-tenghuang", name:"藤黄", group:"dark",  bg:"#1c0d0c", accent:"#ffd111" },
    { id:"dark-fuzi",      name:"撫子", group:"dark",  bg:"#1e1211", accent:"#dc7b8a" },
    { id:"dark-lixiu",     name:"利休", group:"dark",  bg:"#121016", accent:"#888e7e" },
    { id:"dark-falan",     name:"法兰", group:"dark",  bg:"#040a14", accent:"#318ce7" },
    { id:"dark-fahong",    name:"法红", group:"dark",  bg:"#0c0f16", accent:"#e32636" },
    { id:"dark-tianlan",   name:"天蓝", group:"dark",  bg:"#210f08", accent:"#4a90c2" },
    { id:"dark-anjin",     name:"暗金", group:"dark",  bg:"#14100b", accent:"#b8912f" },
    { id:"light-guanlv",   name:"官绿", group:"light", bg:"#f5f2e8", accent:"#2a6e3f" },
    { id:"light-jiangzi",  name:"绛紫", group:"light", bg:"#f0e2b6", accent:"#6b2c4a" },
    { id:"light-guzi",     name:"古紫", group:"light", bg:"#f8f2f6", accent:"#895b8a" },
    { id:"light-huaran",   name:"花染", group:"light", bg:"#fef4f4", accent:"#d7003a" },
    { id:"light-pulan",    name:"普蓝", group:"light", bg:"#f5f3ef", accent:"#003153" },
    { id:"light-xina",     name:"锡纳", group:"light", bg:"#f6f2ed", accent:"#8a5a2b" },
    { id:"light-songlv",   name:"松绿", group:"light", bg:"#e8e6e1", accent:"#2e5c46" },
    { id:"light-zhuanhong",name:"砖红", group:"light", bg:"#f1e6cc", accent:"#9e3b2e" }
  ];
  /* demo 历史版本的主题 id 映射到现主题，升级不掉配置 */
  var THEME_REMAP = {
    "dark-aurora":"dark-anjin","dark-obsidian":"dark-tianqing","dark-ember":"dark-tenghuang","dark-forest":"dark-lixiu",
    "dark-zijin":"dark-anjin","dark-shanchui":"dark-tenghuang","dark-rikuyu":"dark-lixiu","dark-ehuang":"dark-tenghuang",
    "dark-falanxi":"dark-falan","dark-jin":"dark-anjin","dark-maihuang":"dark-tenghuang",
    "light-cloud":"light-huaran","light-mist":"light-songlv","light-cream":"light-zhuanhong","light-sakura":"light-huaran",
    "light-yingzi":"light-huaran","light-guanyao":"light-guanlv","light-yinzhu":"light-huaran","light-xuesong":"light-songlv",
    "light-gudaizi":"light-guzi","light-hong":"light-huaran","light-pulushi":"light-pulan",
    "light-falanxihong":"light-huaran","light-anjin":"light-jiangzi"
  };
  var DEFAULT_THEME = { dark:"dark-tianqing", light:"light-guanlv" };
  var THEME_KEY = "vuque-theme-v2";
  var theme = { mode:"system", dark:DEFAULT_THEME.dark, light:DEFAULT_THEME.light };
  var systemDarkMq = window.matchMedia("(prefers-color-scheme: dark)");

  var settingsBtn = $("#settingsBtn");
  var settingsMenu = $("#settingsMenu");
  var themeList = $("#themeList");

  function themeById(id){
    for (var i = 0; i < THEMES.length; i++){
      if (THEMES[i].id === id) return THEMES[i];
    }
    return null;
  }
  function effectiveMode(){
    if (theme.mode === "system") return systemDarkMq.matches ? "dark" : "light";
    return theme.mode;
  }
  function currentTheme(){
    return themeById(theme[effectiveMode()]) || themeById(DEFAULT_THEME[effectiveMode()]);
  }

  function loadTheme(){
    /* 首帧引导脚本已完成迁移并写入 vuque-theme-v2，这里只读与校验 */
    try {
      var raw = localStorage.getItem(THEME_KEY);
      if (!raw) return;
      var o = JSON.parse(raw);
      if (!o) return;
      if (o.mode === "dark" || o.mode === "light" || o.mode === "system") theme.mode = o.mode;
      if (themeById(o.dark) && themeById(o.dark).group === "dark") theme.dark = o.dark;
      else if (THEME_REMAP[o.dark] && themeById(THEME_REMAP[o.dark])) theme.dark = THEME_REMAP[o.dark];
      if (themeById(o.light) && themeById(o.light).group === "light") theme.light = o.light;
      else if (THEME_REMAP[o.light] && themeById(THEME_REMAP[o.light])) theme.light = THEME_REMAP[o.light];
    } catch (err) { /* 忽略损坏的持久化数据 */ }
    applyTheme();
  }

  function applyTheme(){
    var eff = effectiveMode();
    document.documentElement.dataset.mode = theme.mode;
    document.documentElement.dataset.theme = theme[eff];
    try { localStorage.setItem(THEME_KEY, JSON.stringify(theme)); } catch (err) { /* 隐私模式等场景 */ }
    syncSettingsMenu();
  }

  /* 跟随系统：系统昼夜变化实时切换到对应组记住的主题（FR-T3/T7） */
  var onSystemSchemeChange = function(){
    if (theme.mode !== "system") return;
    var prev = document.documentElement.dataset.theme;
    applyTheme();
    var now = currentTheme();
    if (now && now.id !== prev) toast("已跟随系统切换主题：" + now.name);
  };
  if (systemDarkMq.addEventListener) systemDarkMq.addEventListener("change", onSystemSchemeChange);
  else if (systemDarkMq.addListener) systemDarkMq.addListener(onSystemSchemeChange);

  function setThemeMode(mode){
    if (theme.mode === mode) return;
    theme.mode = mode;
    applyTheme();
    toast(mode === "dark" ? "主题模式：深色" : (mode === "light" ? "主题模式：浅色" : "主题模式：跟随系统"));
  }

  function setTheme(id){
    var t = themeById(id);
    if (!t || theme[t.group] === id) return;
    theme[t.group] = id;
    applyTheme();
    toast("主题：" + t.name);
  }

  /* 菜单只展示当前生效模式的主题组（FR-T7：不允许跨界组合） */
  function syncSettingsMenu(){
    var eff = effectiveMode();
    settingsMenu.querySelectorAll("[data-theme-mode]").forEach(function(el){
      el.classList.toggle("is-checked", el.dataset.themeMode === theme.mode);
      el.setAttribute("aria-checked", String(el.dataset.themeMode === theme.mode));
    });

    var label = $("#themeListLabel");
    if (label) label.textContent = eff === "dark" ? "深色主题" : "浅色主题";

    var currentId = theme[eff];
    themeList.innerHTML = THEMES.filter(function(t){ return t.group === eff; }).map(function(t){
      return '<button class="menu-item' + (t.id === currentId ? " is-checked" : "") + '" type="button" role="menuitemradio"' +
        ' aria-checked="' + (t.id === currentId) + '" data-theme-id="' + t.id + '">' +
        '<span class="menu-check" aria-hidden="true"></span>' +
        '<span class="theme-swatch" style="--sw-bg:' + t.bg + ';--sw-accent:' + t.accent + '" aria-hidden="true"></span>' +
        t.name + '</button>';
    }).join("");
  }

  function openSettingsMenu(){
    syncSettingsMenu();
    settingsMenu.hidden = false;
    settingsBtn.setAttribute("aria-expanded", "true");
  }
  function closeSettingsMenu(){
    settingsMenu.hidden = true;
    settingsBtn.setAttribute("aria-expanded", "false");
  }

  settingsBtn.addEventListener("click", function(e){
    e.stopPropagation();
    if (settingsMenu.hidden) openSettingsMenu(); else closeSettingsMenu();
  });

  settingsMenu.addEventListener("click", function(e){
    var modeItem = e.target.closest("[data-theme-mode]");
    if (modeItem){
      setThemeMode(modeItem.dataset.themeMode);
      /* 菜单保持展开，便于看到主题列表随之切换为对应组 */
      return;
    }
    var themeItem = e.target.closest("[data-theme-id]");
    if (themeItem) setTheme(themeItem.dataset.themeId);
  });

  document.addEventListener("click", function(e){
    if (settingsMenu.hidden) return;
    if (settingsMenu.contains(e.target) || settingsBtn.contains(e.target)) return;
    closeSettingsMenu();
  });

  /* ---------------- 事件 ---------------- */
  $("#playlistList").addEventListener("click", function(e){
    var renamePl = e.target.closest("[data-rename-pl]");
    if (renamePl){
      e.stopPropagation();
      openRenamePlModal(renamePl.dataset.renamePl);
      return;
    }
    var removePl = e.target.closest("[data-remove-pl]");
    if (removePl){
      e.stopPropagation();
      var pl = playlistById(removePl.dataset.removePl);
      if (pl) openRemovePlModal(pl);
      return;
    }
    var removeDir = e.target.closest("[data-remove-dir]");
    if (removeDir){
      e.stopPropagation();
      openRemoveDirModal(removeDir.dataset.pl, removeDir.dataset.removeDir);
      return;
    }
    var addDir = e.target.closest("[data-add-dir]");
    if (addDir){
      e.stopPropagation();
      openDirModal(addDir.dataset.addDir);
      return;
    }
    var item = e.target.closest(".pl-item");
    if (!item) return;
    state.plFilter = item.dataset.pl === "" ? null : item.dataset.pl;
    state.page = 1;
    renderPlaylists();
    /* 歌词管理视图中切换播放列表：回到歌曲列表视图 */
    if (state.view === "mgr") showList();
    else renderTable();
  });

  $("#playlistList").addEventListener("keydown", function(e){
    if (e.key !== "Enter" && e.key !== " ") return;
    var span = e.target.closest("[data-rename-pl],[data-remove-pl],[data-remove-dir]");
    if (!span) return;
    e.preventDefault();
    span.click();
  });

  /* 行首的播放按钮：只有点它才会播放；其它位置只做选中 */
  $("#trackBody").addEventListener("click", function(e){
    var glyph = e.target.closest("[data-play]");
    if (glyph){
      playTrackById(glyph.dataset.play);
      return;
    }
    var tr = e.target.closest("tr[data-id]");
    if (tr) selectTrackById(tr.dataset.id);
  });
  /* 双击行播放（行首播放按钮区域由单击处理） */
  $("#trackBody").addEventListener("dblclick", function(e){
    if (e.target.closest(".col-index")) return;
    var tr = e.target.closest("tr[data-id]");
    if (tr) playTrackById(tr.dataset.id);
  });
  $("#trackBody").addEventListener("keydown", function(e){
    if (e.key !== "Enter") return;
    var tr = e.target.closest("tr[data-id]");
    if (!tr) return;
    e.preventDefault();
    playTrackById(tr.dataset.id);
  });

  /* 封面即播放按钮：点击封面切换播放 */
  $("#npArt").addEventListener("click", function(){
    if (state.currentId !== null) togglePlay();
  });
  $("#detailArt").addEventListener("click", function(){
    if (state.currentId !== null) togglePlay();
  });

  $("#playBtn").addEventListener("click", togglePlay);
  $("#prevBtn").addEventListener("click", prevTrack);
  $("#nextBtn").addEventListener("click", nextTrack);

  $("#shuffleBtn").addEventListener("click", function(){
    state.shuffle = !state.shuffle;
    renderPlayer();
    toast(state.shuffle ? "已开启随机播放" : "已关闭随机播放");
  });

  $("#repeatBtn").addEventListener("click", function(){
    state.repeat = state.repeat === "all" ? "one" : (state.repeat === "one" ? "off" : "all");
    renderPlayer();
    toast(state.repeat === "all" ? "列表循环" : (state.repeat === "one" ? "单曲循环" : "不循环"));
  });

  var seekInput = $("#seekInput");
  seekInput.addEventListener("input", function(){
    if (!currentTrack()) return;
    state.progress = Number(seekInput.value);
    seekInput.style.setProperty("--p", (state.progress / currentTrack().duration * 100) + "%");
    $("#timeCurrent").textContent = fmtTime(state.progress);
    highlightLyric();
  });

  var volInput = $("#volumeInput");
  volInput.style.setProperty("--p", state.volume + "%");
  volInput.addEventListener("input", function(){
    state.volume = Number(volInput.value);
    if (state.volume > 0) state.lastVolume = state.volume;
    volInput.style.setProperty("--p", state.volume + "%");
    updateVolumeIcon();
  });

  function updateVolumeIcon(){
    var icon = $("#volumeIcon");
    if (state.volume === 0){
      icon.innerHTML = '<path d="M11 5 6.5 9H3v6h3.5L11 19V5Z"/><path d="M16 9.5l5 5M21 9.5l-5 5"/>';
      $("#muteBtn").setAttribute("aria-label", "取消静音");
    } else if (state.volume < 45){
      icon.innerHTML = '<path d="M11 5 6.5 9H3v6h3.5L11 19V5Z"/><path d="M15.5 9.5a4 4 0 0 1 0 5"/>';
      $("#muteBtn").setAttribute("aria-label", "静音");
    } else {
      icon.innerHTML = '<path d="M11 5 6.5 9H3v6h3.5L11 19V5Z"/><path d="M15.5 8.5a5 5 0 0 1 0 7"/><path d="M18.5 6a9 9 0 0 1 0 12"/>';
      $("#muteBtn").setAttribute("aria-label", "静音");
    }
  }

  $("#muteBtn").addEventListener("click", function(){
    if (state.volume === 0){
      state.volume = state.lastVolume || 60;
    } else {
      state.lastVolume = state.volume;
      state.volume = 0;
    }
    volInput.value = state.volume;
    volInput.style.setProperty("--p", state.volume + "%");
    updateVolumeIcon();
  });

  $("#pages").addEventListener("click", function(e){
    var btn = e.target.closest("[data-page]");
    if (!btn || btn.disabled) return;
    var v = btn.dataset.page;
    var total = Math.max(1, Math.ceil(filteredTracks().length / state.pageSize));
    if (v === "prev") state.page = Math.max(1, state.page - 1);
    else if (v === "next") state.page = Math.min(total, state.page + 1);
    else state.page = Number(v);
    renderTable();
    $("#content").scrollTop = 0;
  });

  $("#searchInput").addEventListener("input", function(e){
    state.query = e.target.value;
    state.page = 1;
    renderTable();
  });

  $("#clearFilterBtn").addEventListener("click", function(){
    state.query = "";
    state.plFilter = null;
    state.page = 1;
    $("#searchInput").value = "";
    renderPlaylists();
    renderTable();
  });

  $("#detailBtn").addEventListener("click", function(){
    if (state.view === "list") showDetail(); else showList();
  });
  $("#backBtn").addEventListener("click", showList);
  $("#lyricsModeBtn").addEventListener("click", showLyrics);
  $("#backDetailBtn").addEventListener("click", showDetail);
  $("#lyricsMgrBtn").addEventListener("click", showLyricsMgr);

  /* ---------------- 歌词上传与删除（LYM） ---------------- */
  var lyricsFileInput = $("#lyricsFileInput");
  var pendingLyricsTrack = null;

  $("#uploadLyricsBtn").addEventListener("click", function(){
    var t = currentTrack();
    if (!t){
      toast("请先选择一首歌曲");
      return;
    }
    pendingLyricsTrack = t.id;
    lyricsFileInput.value = "";
    lyricsFileInput.click();
  });

  lyricsFileInput.addEventListener("change", function(){
    var t = trackById(pendingLyricsTrack);
    pendingLyricsTrack = null;
    var file = lyricsFileInput.files && lyricsFileInput.files[0];
    if (!t || !file) return;
    var reader = new FileReader();
    reader.onload = function(){
      var content = String(reader.result || "");
      if (!content.trim()){
        toast("歌词文件内容为空，未做更改");
        return;
      }
      /* LYM-5：重复上传替换；新副本进歌词库，旧副本清理 */
      var ext = file.name.toLowerCase().slice(file.name.lastIndexOf(".")) || ".lrc";
      if (ext !== ".lrc" && ext !== ".txt") ext = ".lrc";
      var token = Date.now().toString(36).slice(-6);
      lyricsLib = lyricsLib.filter(function(e){ return e.songTitle !== t.title; });
      lyricsLib.push({
        path: "歌词库\\" + t.title + "-" + token + ext,
        songTitle: t.title,
        content: content,
        added: nowStamp()
      });
      saveLyricsLib();
      if (state.view === "detail") renderDetail();
      if (state.view === "mgr") renderLyricsMgr();
      toast("已为《" + t.title + "》上传歌词，歌词已存入歌词库");
    };
    reader.onerror = function(){
      /* LYM-9：失败不破坏现状 */
      toast("歌词上传失败，原歌词状态不变");
    };
    reader.readAsText(file);
  });

  $("#lyricsMgrBody").addEventListener("click", function(e){
    var del = e.target.closest("[data-del-lyric]");
    if (!del) return;
    var path = del.dataset.delLyric;
    lyricsLib = lyricsLib.filter(function(en){ return en.path !== path; });
    saveLyricsLib();
    renderLyricsMgr();
    $("#trackChip").textContent = lyricsLib.length + " 条";
    if (state.view === "detail") renderDetail();
    toast("已删除歌词，关联曲目回到无歌词状态");
  });

  /* 新建 / 重命名播放列表弹层 */
  var plModal = $("#playlistModal");
  var pendingRenamePl = null;
  function openPlModal(){
    pendingRenamePl = null;
    $("#playlistModalTitle").textContent = "新建播放列表";
    $("#plConfirm").textContent = "创建";
    plModal.hidden = false;
    var input = $("#plNameInput");
    input.value = "";
    setTimeout(function(){ input.focus(); }, 30);
  }
  function openRenamePlModal(plId){
    var pl = playlistById(plId);
    if (!pl) return;
    pendingRenamePl = plId;
    $("#playlistModalTitle").textContent = "重命名播放列表";
    $("#plConfirm").textContent = "保存";
    plModal.hidden = false;
    var input = $("#plNameInput");
    input.value = pl.name;
    setTimeout(function(){ input.focus(); input.select(); }, 30);
  }
  function closePlModal(){
    plModal.hidden = true;
    pendingRenamePl = null;
  }

  $("#newPlaylistBtn").addEventListener("click", openPlModal);
  $("#plCancel").addEventListener("click", closePlModal);
  plModal.addEventListener("click", function(e){ if (e.target === plModal) closePlModal(); });

  $("#plConfirm").addEventListener("click", function(){
    var name = $("#plNameInput").value.trim();
    if (!name){
      toast("请输入播放列表名称");
      return;
    }
    if (pendingRenamePl){
      var pl = playlistById(pendingRenamePl);
      if (!pl){
        closePlModal();
        return;
      }
      var dup = state.playlists.some(function(p){
        return p.id !== pl.id && p.name.toLowerCase() === name.toLowerCase();
      });
      if (dup){
        toast("已存在同名播放列表");
        return;
      }
      pl.name = name;
      closePlModal();
      renderAll();
      toast("已重命名为「" + name + "」");
      return;
    }
    var exists = state.playlists.some(function(p){ return p.name.toLowerCase() === name.toLowerCase(); });
    if (exists){
      toast("已存在同名播放列表");
      return;
    }
    var newPl = { id: "pl-" + Date.now(), name: name, dirs: [] };
    state.playlists.push(newPl);
    closePlModal();
    state.plFilter = newPl.id;
    state.page = 1;
    renderAll();
    toast("已创建播放列表「" + name + "」，添加目录即可索引音乐");
  });

  /* 双击播放列表名称直接改名 */
  $("#playlistList").addEventListener("dblclick", function(e){
    var item = e.target.closest(".pl-item");
    var onText = e.target.closest(".pl-text,.pl-ico");
    if (item && item.dataset.pl && onText) openRenamePlModal(item.dataset.pl);
  });

  $("#plNameInput").addEventListener("keydown", function(e){
    if (e.key === "Enter"){ e.preventDefault(); $("#plConfirm").click(); }
  });

  /* 添加目录弹层（递归索引到播放列表） */
  var modal = $("#dirModal");
  var pendingAddPl = null;
  function openDirModal(plId){
    var pl = playlistById(plId);
    if (!pl) return;
    pendingAddPl = plId;
    $("#dirModalTitle").textContent = "添加目录到「" + pl.name + "」";
    modal.hidden = false;
    var input = $("#dirPathInput");
    input.value = "E:\\Music";
    setTimeout(function(){ input.focus(); input.select(); }, 30);
  }
  function closeModal(){
    modal.hidden = true;
    pendingAddPl = null;
  }

  $("#dirCancel").addEventListener("click", closeModal);
  modal.addEventListener("click", function(e){ if (e.target === modal) closeModal(); });

  $("#dirConfirm").addEventListener("click", function(){
    var pl = playlistById(pendingAddPl);
    if (!pl){
      closeModal();
      return;
    }
    var path = $("#dirPathInput").value.trim();
    if (!path){
      toast("请输入目录路径");
      return;
    }
    if (path.slice(-1) !== "\\" && path.slice(-1) !== "/") path = path + "\\";
    var isDup = pl.dirs.some(function(d){ return d.path.toLowerCase() === path.toLowerCase(); });
    if (isDup){
      toast("该目录已在此播放列表中");
      return;
    }
    var dir = { id: "d-" + Date.now(), path: path };
    pl.dirs.push(dir);
    var added = 0;
    for (var k = 0; k < 4; k++){
      var title = SPARE[state.spareIndex % SPARE.length];
      state.spareIndex++;
      var sub = SUBS[k % SUBS.length];
      var dirPath = sub ? path + sub : path;
      state.tracks.push(makeTrack("t" + Date.now() + "-" + k, title, pl.id, dir.id, dirPath, state.tracks.length + k));
      added++;
    }
    closeModal();
    state.plFilter = pl.id;
    state.query = "";
    $("#searchInput").value = "";
    state.page = 1;
    renderAll();
    if (state.currentId === null && state.tracks.length) playTrackById(state.tracks[0].id);
    toast("已添加目录，递归扫描到 " + added + " 首歌曲");
  });

  $("#dirPathInput").addEventListener("keydown", function(e){
    if (e.key === "Enter"){ e.preventDefault(); $("#dirConfirm").click(); }
  });

  /* 移除确认弹层（播放列表 / 目录共用） */
  var pendingRemove = null;
  function openRemovePlModal(pl){
    pendingRemove = { type: "pl", id: pl.id, name: pl.name };
    $("#removeModalTitle").textContent = "移除播放列表";
    $("#removeModalText").innerHTML = '确定要移除播放列表「' + esc(pl.name) + '」吗？<br>其中索引的所有歌曲也会一并移除。';
    $("#removeModal").hidden = false;
  }
  function openRemoveDirModal(plId, dirId){
    var pl = playlistById(plId);
    if (!pl) return;
    var dir = null;
    pl.dirs.forEach(function(d){ if (d.id === dirId) dir = d; });
    if (!dir) return;
    pendingRemove = { type: "dir", plId: plId, dirId: dirId, path: dir.path };
    $("#removeModalTitle").textContent = "移除目录";
    $("#removeModalText").innerHTML = '确定要从播放列表「' + esc(pl.name) + '」中移除目录「' + esc(dir.path) + '」吗？<br>该目录递归索引的歌曲会一并移除。';
    $("#removeModal").hidden = false;
  }
  function closeRemoveModal(){
    $("#removeModal").hidden = true;
    pendingRemove = null;
  }
  $("#removeCancel").addEventListener("click", closeRemoveModal);
  $("#removeModal").addEventListener("click", function(e){ if (e.target === $("#removeModal")) closeRemoveModal(); });
  $("#removeConfirm").addEventListener("click", function(){
    var p = pendingRemove;
    closeRemoveModal();
    if (!p) return;
    if (p.type === "pl"){
      state.playlists = state.playlists.filter(function(x){ return x.id !== p.id; });
      state.tracks = state.tracks.filter(function(t){ return t.playlistId !== p.id; });
      if (state.plFilter === p.id) state.plFilter = null;
      toast("已移除播放列表 " + p.name);
    } else {
      var pl = playlistById(p.plId);
      if (pl) pl.dirs = pl.dirs.filter(function(d){ return d.id !== p.dirId; });
      state.tracks = state.tracks.filter(function(t){ return !(t.playlistId === p.plId && t.dirId === p.dirId); });
      toast("已移除目录 " + p.path);
    }
    /* 当前播放的歌曲被移除：停止播放并回到未选择状态 */
    if (!trackById(state.currentId)){
      state.currentId = null;
      state.playing = false;
      state.progress = 0;
      state.loadedId = null;
    }
    if (!trackById(state.selectedIndex)){
      state.selectedIndex = trackById(state.currentId) ? state.currentId : null;
    }
    state.page = 1;
    renderAll();
  });

  /* 全局键盘（与 Qt 快捷键一致：全局拦截，含搜索框内） */
  document.addEventListener("keydown", function(e){
    if (!settingsMenu.hidden){
      if (e.key === "Escape") closeSettingsMenu();
      return;
    }
    if (!plModal.hidden){
      if (e.key === "Escape") closePlModal();
      return;
    }
    if (!modal.hidden){
      if (e.key === "Escape") closeModal();
      return;
    }
    if (!$("#removeModal").hidden){
      if (e.key === "Escape") closeRemoveModal();
      return;
    }
    if (e.key === " "){
      e.preventDefault();
      togglePlay();
    } else if (e.key === "ArrowRight"){
      e.preventDefault();
      if (currentTrack()){
        state.progress = Math.min(currentTrack().duration, state.progress + 5);
        renderPlayer();
        highlightLyric();
      }
    } else if (e.key === "ArrowLeft"){
      e.preventDefault();
      if (currentTrack()){
        state.progress = Math.max(0, state.progress - 5);
        renderPlayer();
        highlightLyric();
      }
    } else if ((e.ctrlKey || e.metaKey) && (e.key === "d" || e.key === "D")){
      e.preventDefault();
      if (state.view !== "list" || currentTrack()){
        if (state.view === "list") showDetail(); else showList();
      }
    } else if (e.key === "/"){
      e.preventDefault();
      if (state.view !== "list") showList();
      $("#searchInput").focus();
    }
  });

  /* ---------------- 启动 ---------------- */
  loadTheme();
  loadLyricsLib();
  buildLibrary();
  updatePageSize();
  renderAll();
  updateVolumeIcon();
  showList();

  if (window.ResizeObserver){
    new ResizeObserver(function(){ renderTable(); }).observe($("#tableCard"));
  } else {
    window.addEventListener("resize", function(){ renderTable(); });
  }
})();
