/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/*
 * Series become a row of toggle buttons. Selecting a series in one feature
 * selects it in all features, and the choice is kept for the session.
 */
var SML_SERIES_KEY = 'sml-selected-series';
var SML_MODE_KEY = 'sml-view-mode';
var smlSeriesListeners = [];

function smlSelectSeries(name) {
  smlSeriesListeners.forEach(function (listener) {
    listener(name);
  });
  if (name) {
    sessionStorage.setItem(SML_SERIES_KEY, name);
  } else {
    sessionStorage.removeItem(SML_SERIES_KEY);
  }
}

function initSmlSeriesButtons() {
  var panels = [];
  var select = smlSelectSeries;

  smlSeriesListeners.push(function (name) {
    panels.forEach(function (panel) {
      var on = panel.dataset.series === name;
      panel.hidden = !on;
      panel.smlButton.classList.toggle('selected', on);
      panel.smlButton.setAttribute('aria-pressed', on ? 'true' : 'false');
    });
  });

  document.querySelectorAll('.sml-feature-view .sml-series-list').forEach(function (list, i) {
    var bar = document.createElement('div');
    bar.className = 'sml-series-buttons';
    bar.setAttribute('role', 'group');
    bar.setAttribute('aria-label', 'Series');

    list.querySelectorAll('.sml-series').forEach(function (panel, j) {
      var name = panel.querySelector('.sml-series-title').textContent.trim();
      var button = document.createElement('button');
      panel.dataset.series = name;
      panel.id = panel.id || 'sml-series-' + i + '-' + j;
      panel.hidden = true;
      panel.smlButton = button;
      panels.push(panel);

      button.type = 'button';
      button.className = 'sml-tag';
      button.textContent = name;
      button.setAttribute('aria-pressed', 'false');
      button.setAttribute('aria-controls', panel.id);
      button.addEventListener('click', function () {
        var top = button.getBoundingClientRect().top;
        select(button.classList.contains('selected') ? null : name);
        window.scrollBy(0, button.getBoundingClientRect().top - top);
      });
      bar.appendChild(button);
    });

    list.classList.add('sml-enhanced');
    list.prepend(bar);

    var unsupported = list.nextElementSibling;
    if (unsupported && unsupported.classList.contains('sml-unsupported')) {
      bar.after(unsupported);
    }
  });

  var last = sessionStorage.getItem(SML_SERIES_KEY);
  if (last) {
    select(last);
  }
}

/*
 * The table view is built from the list markup, so the page source keeps a
 * single, plain-text copy of the data.
 */
function smlCollect(view) {
  var series = [];
  var features = [];
  var current = null;
  var done = false;

  Array.prototype.forEach.call(view.children, function (el) {
    if (done || el.classList.contains('sml-devices-title') || el.classList.contains('sml-devices')) {
      done = true;
      return;
    }
    if (el.classList.contains('sml-feature-title')) {
      current = { title: el, details: [], notes: [], cells: {} };
      features.push(current);
    }
    if (!current) {
      return;
    }
    el.classList.add('sml-list-item');
    if (el.classList.contains('sml-detail')) {
      current.details.push(el);
    } else if (el.classList.contains('sml-note')) {
      current.notes.push(el);
    } else if (el.classList.contains('sml-series-list')) {
      smlCollectCells(el, current.cells);
    }
  });

  view.querySelectorAll('.sml-devices-series').forEach(function (heading) {
    var grid = heading.nextElementSibling;
    var devices = [];
    if (grid && grid.classList.contains('sml-device-grid')) {
      grid.querySelectorAll('.sml-device-card').forEach(function (card) {
        devices.push({ name: card.querySelector('.sml-device-name').textContent.trim(), id: card.id });
      });
    }
    series.push({ name: heading.textContent.trim(), devices: devices });
  });
  return { series: series, features: features };
}

function smlCollectCells(list, cells) {
  list.querySelectorAll('.sml-series').forEach(function (panel) {
    var notes = {};
    panel.querySelectorAll(':scope > p.sml-note').forEach(function (p) {
      var mark = p.querySelector('.sml-mark');
      if (mark) {
        notes[mark.textContent.trim()] = p;
      }
    });
    panel.querySelectorAll('.sml-status-row').forEach(function (row) {
      var status = ['supported', 'experimental', 'deprecated'].filter(function (s) {
        return row.classList.contains('sml-row-' + s);
      })[0];
      row.querySelectorAll('a.sml-device').forEach(function (tag) {
        var mark = tag.querySelector('.sml-mark');
        var marks = mark ? Array.from(mark.textContent.trim()) : [];
        cells[tag.firstChild.textContent.trim()] = {
          status: status,
          notes: marks.map(function (m) { return notes[m]; }).filter(Boolean)
        };
      });
    });
  });
}

/* Text for screen readers and text extraction only */
function smlHidden(text) {
  var span = document.createElement('span');
  span.className = 'sml-sr';
  span.textContent = text;
  return span;
}

function smlNoteText(p) {
  var copy = p.cloneNode(true);
  copy.classList.remove('sml-list-item');
  var mark = copy.querySelector('.sml-mark');
  if (mark) {
    mark.remove();
  }
  return copy;
}

function initSmlMatrices() {
  var STATUS = {
    supported: ['\u2714', 'Supported'],
    experimental: ['\u25D0', 'Experimental'],
    deprecated: ['\u26A0', 'Deprecated']
  };
  var modeButtons = [];
  var views = [];

  function setMode(mode) {
    views.forEach(function (view) {
      view.classList.toggle('sml-mode-table', mode === 'table');
      view.classList.toggle('sml-mode-list', mode !== 'table');
    });
    modeButtons.forEach(function (button) {
      var on = button.dataset.mode === mode;
      button.classList.toggle('selected', on);
      button.setAttribute('aria-pressed', on ? 'true' : 'false');
    });
    sessionStorage.setItem(SML_MODE_KEY, mode);
  }

  document.querySelectorAll('.sml-feature-view').forEach(function (view) {
    var data = smlCollect(view);
    if (!data.series.length || !data.features.length) {
      return;
    }
    views.push(view);

    var modes = document.createElement('div');
    modes.className = 'sml-view-switch';
    modes.setAttribute('role', 'group');
    modes.setAttribute('aria-label', 'Layout');
    [['table', 'Table'], ['list', 'List']].forEach(function (mode) {
      var button = document.createElement('button');
      button.type = 'button';
      button.className = 'sml-tag';
      button.dataset.mode = mode[0];
      button.textContent = mode[1];
      button.addEventListener('click', function () {
        var top = button.getBoundingClientRect().top;
        setMode(mode[0]);
        window.scrollBy(0, button.getBoundingClientRect().top - top);
      });
      modeButtons.push(button);
      modes.appendChild(button);
    });

    var matrix = document.createElement('div');
    matrix.className = 'sml-matrix';
    var bar = document.createElement('div');
    bar.className = 'sml-series-buttons';
    bar.setAttribute('role', 'group');
    bar.setAttribute('aria-label', 'Series');
    var body = document.createElement('div');
    matrix.append(bar, body);

    var buttons = data.series.map(function (s) {
      var button = document.createElement('button');
      button.type = 'button';
      button.className = 'sml-tag';
      button.textContent = s.name;
      button.addEventListener('click', function () {
        var top = button.getBoundingClientRect().top;
        smlSelectSeries(s.name);
        window.scrollBy(0, button.getBoundingClientRect().top - top);
      });
      bar.appendChild(button);
      return button;
    });

    function render(name) {
      var index = Math.max(0, data.series.findIndex(function (s) { return s.name === name; }));
      var series = data.series[index];
      buttons.forEach(function (button, i) {
        button.classList.toggle('selected', i === index);
        button.setAttribute('aria-pressed', i === index ? 'true' : 'false');
      });

      var numbers = new Map();
      var notes = [];
      function marks(paragraphs) {
        var result = paragraphs.map(function (p) {
          var copy = smlNoteText(p);
          var key = copy.textContent.trim();
          if (!numbers.has(key)) {
            numbers.set(key, numbers.size + 1);
            notes.push(copy);
          }
          return numbers.get(key);
        });
        if (!result.length) {
          return null;
        }
        var sup = document.createElement('sup');
        sup.className = 'sml-mark';
        sup.append(smlHidden(' ['), result.join(','), smlHidden(']'));
        return sup;
      }

      var wrap = document.createElement('div');
      wrap.className = 'sml-matrix-wrap';
      var table = document.createElement('table');
      table.className = 'sml-matrix-table';
      var head = table.createTHead().insertRow();
      var corner = document.createElement('th');
      corner.textContent = 'Feature';
      head.appendChild(corner);
      series.devices.forEach(function (device) {
        var th = document.createElement('th');
        th.className = 'sml-matrix-device';
        var link = document.createElement('a');
        link.className = 'sml-tag sml-device';
        link.href = '#' + device.id;
        link.textContent = device.name;
        th.appendChild(link);
        head.appendChild(th);
      });

      var tbody = table.createTBody();
      data.features.forEach(function (feature) {
        var row = tbody.insertRow();
        var name = document.createElement('th');
        name.scope = 'row';
        name.textContent = feature.title.textContent.trim();
        var mark = marks(feature.notes);
        if (mark) {
          name.appendChild(mark);
        }
        feature.details.forEach(function (detail) {
          var line = document.createElement('div');
          line.className = 'sml-matrix-detail';
          line.append.apply(line, Array.from(detail.cloneNode(true).childNodes));
          name.appendChild(line);
        });
        row.appendChild(name);

        series.devices.forEach(function (device) {
          var cell = row.insertCell();
          var value = feature.cells[device.name];
          var symbol = value ? STATUS[value.status][0] : '\u2013';
          var label = value ? STATUS[value.status][1] : 'Not supported';
          var text = smlHidden(' ' + label);
          cell.className = 'sml-cell-' + (value ? value.status : 'none');
          cell.title = feature.title.textContent.trim() + ' on ' + device.name + ': ' + label;
          cell.append(symbol, text);
          if (!value) {
            return;
          }
          var cellMark = marks(value.notes);
          if (cellMark) {
            cell.appendChild(cellMark);
          }
        });
      });
      wrap.appendChild(table);

      var legend = document.createElement('p');
      legend.className = 'sml-matrix-legend';
      legend.innerHTML =
        '<span class="sml-cell-supported">\u2714</span> Supported ' +
        '<span class="sml-cell-experimental">\u25D0</span> Experimental ' +
        '<span class="sml-cell-deprecated">\u26A0</span> Deprecated ' +
        '<span class="sml-cell-none">\u2013</span> Not supported';

      body.replaceChildren(wrap, legend);
      notes.forEach(function (note, i) {
        var mark = document.createElement('span');
        mark.className = 'sml-mark';
        mark.append(smlHidden('['), String(i + 1), smlHidden(']'));
        note.prepend(mark, ' ');
        body.appendChild(note);
      });
    }

    smlSeriesListeners.push(function (name) {
      if (name) {
        render(name);
      }
    });
    render(sessionStorage.getItem(SML_SERIES_KEY));
    view.prepend(modes, matrix);
  });

  if (views.length) {
    setMode(sessionStorage.getItem(SML_MODE_KEY) || 'table');
  }

  /* Links into the list, for example from the device summaries, need the list visible */
  document.addEventListener('click', function (e) {
    var link = e.target.closest('a[href^="#"]');
    var target = link && document.getElementById(decodeURIComponent(link.hash.slice(1)));
    if (target && target.classList.contains('sml-list-item')) {
      setMode('list');
    }
  }, true);
}

/* Device links open the device summary in a popup instead of jumping to it. */
function initSmlDevicePopup() {
  var dialog = document.createElement('dialog');
  if (!document.querySelector('.sml-feature-view') || typeof dialog.showModal !== 'function') {
    return;
  }

  dialog.className = 'sml-device-dialog';
  dialog.innerHTML =
    '<button type="button" class="sml-dialog-close" aria-label="Close">&times;</button>' +
    '<div class="sml-dialog-body"></div>';
  document.body.appendChild(dialog);

  var body = dialog.querySelector('.sml-dialog-body');
  dialog.querySelector('.sml-dialog-close').addEventListener('click', function () {
    dialog.close();
  });
  dialog.addEventListener('click', function (e) {
    if (e.target === dialog || e.target.closest('a[href^="#"]')) {
      dialog.close();
    }
  });

  document.addEventListener('click', function (e) {
    var link = e.target.closest('.sml-feature-view a.sml-device');
    var card = link && document.getElementById(link.hash.slice(1));
    if (!card) {
      return;
    }
    e.preventDefault();
    var copy = card.cloneNode(true);
    copy.removeAttribute('id');
    body.replaceChildren(copy);
    dialog.showModal();
  });
}

/*
 * The device summaries of one series at a time are shown from a row of series
 * buttons; the device popup shows the same content.
 */
function initSmlDeviceSections() {
  var grids = [];

  document.querySelectorAll('.sml-feature-view > .sml-devices-title').forEach(function (title) {
    var bar = document.createElement('div');
    bar.className = 'sml-series-buttons sml-devices-buttons';
    bar.setAttribute('role', 'group');
    bar.setAttribute('aria-label', 'Series');
    var entries = [];

    title.parentElement.querySelectorAll(':scope > .sml-devices-series').forEach(function (heading, i) {
      var grid = heading.nextElementSibling;
      if (!grid || !grid.classList.contains('sml-device-grid')) {
        return;
      }
      var button = document.createElement('button');
      button.type = 'button';
      button.className = 'sml-tag';
      button.textContent = heading.textContent.trim();
      button.setAttribute('aria-pressed', 'false');
      grid.id = grid.id || 'sml-devices-' + grids.length;
      button.setAttribute('aria-controls', grid.id);
      heading.hidden = true;
      grid.hidden = true;
      grid.smlShow = function () {
        entries.forEach(function (entry) {
          var on = entry.grid === grid;
          entry.grid.hidden = !on;
          entry.button.classList.toggle('selected', on);
          entry.button.setAttribute('aria-pressed', on ? 'true' : 'false');
        });
      };
      button.addEventListener('click', function () {
        if (button.classList.contains('selected')) {
          grid.hidden = true;
          button.classList.remove('selected');
          button.setAttribute('aria-pressed', 'false');
        } else {
          grid.smlShow();
        }
      });
      entries.push({ button: button, grid: grid });
      grids.push(grid);
      bar.appendChild(button);
    });

    if (entries.length) {
      title.after(bar);
    }
  });

  function openTarget() {
    var target = location.hash && document.getElementById(decodeURIComponent(location.hash.slice(1)));
    var grid = target && target.closest('.sml-device-grid');
    if (grid && grid.hidden && grid.smlShow) {
      grid.smlShow();
      target.scrollIntoView();
    }
  }
  if (grids.length) {
    window.addEventListener('hashchange', openTarget);
    openTarget();
  }
}

document.addEventListener('DOMContentLoaded', function () {
  initSmlDeviceSections();
  initSmlSeriesButtons();
  initSmlMatrices();
  initSmlDevicePopup();
});
