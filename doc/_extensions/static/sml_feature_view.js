/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/*
 * Each feature view has its data as JSON in a script element, written by the
 * sml_feature_view extension. The views are built from that data, and the
 * page elements are found only by the IDs listed in it.
 */
var SML_SERIES_KEY = 'sml-selected-series';
var SML_MODE_KEY = 'sml-view-mode';
var smlSeriesListeners = [];

function smlViews() {
  var views = [];
  document.querySelectorAll('script.sml-data').forEach(function (script) {
    try {
      views.push(JSON.parse(script.textContent));
    } catch (e) {
      console.error('sml_feature_view: invalid data', e);
    }
  });
  return views;
}

function smlById(id) {
  return id ? document.getElementById(id) : null;
}

/*
 * Series become a row of toggle buttons. Selecting a series in one feature
 * selects it in all features, and the choice is kept for the session.
 */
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

function smlButton(text, onClick) {
  var button = document.createElement('button');
  button.type = 'button';
  button.className = 'sml-tag';
  button.textContent = text;
  button.setAttribute('aria-pressed', 'false');
  button.addEventListener('click', function () {
    var top = button.getBoundingClientRect().top;
    onClick();
    window.scrollBy(0, button.getBoundingClientRect().top - top);
  });
  return button;
}

function smlButtonBar(label, className) {
  var bar = document.createElement('div');
  bar.className = 'sml-series-buttons' + (className ? ' ' + className : '');
  bar.setAttribute('role', 'group');
  bar.setAttribute('aria-label', label);
  return bar;
}

function smlPress(button, on) {
  button.classList.toggle('selected', on);
  button.setAttribute('aria-pressed', on ? 'true' : 'false');
}

function initSmlSeriesButtons(views) {
  var panels = [];

  smlSeriesListeners.push(function (name) {
    panels.forEach(function (entry) {
      var on = entry.name === name;
      entry.panel.hidden = !on;
      smlPress(entry.button, on);
    });
  });

  views.forEach(function (data) {
    data.features.forEach(function (feature) {
      var list = smlById(feature.series_list);
      if (!list) {
        return;
      }
      var bar = smlButtonBar('Series');
      data.series.forEach(function (series, k) {
        var panel = smlById(feature.panels[k]);
        if (!panel) {
          return;
        }
        var button = smlButton(series.name, function () {
          smlSelectSeries(button.classList.contains('selected') ? null : series.name);
        });
        button.setAttribute('aria-controls', panel.id);
        panel.hidden = true;
        panels.push({ name: series.name, panel: panel, button: button });
        bar.appendChild(button);
      });
      list.classList.add('sml-enhanced');
      list.prepend(bar);
      var unsupported = smlById(feature.unsupported);
      if (unsupported) {
        bar.after(unsupported);
      }
    });
  });

  var last = sessionStorage.getItem(SML_SERIES_KEY);
  if (last) {
    smlSelectSeries(last);
  }
}

/* Text for screen readers and text extraction only */
function smlHidden(text) {
  var span = document.createElement('span');
  span.className = 'sml-sr';
  span.textContent = text;
  return span;
}

function smlCopyContent(element) {
  return Array.from(element.cloneNode(true).childNodes);
}

/*
 * The table view shows one series at a time, with the notes of the series
 * numbered below the table.
 */
function initSmlMatrices(views) {
  var STATUS = {
    supported: ['\u2714', 'Supported'],
    experimental: ['\u25D0', 'Experimental'],
    deprecated: ['\u26A0', 'Deprecated']
  };
  var modeButtons = [];
  var elements = [];
  var listIds = new Set();

  function setMode(mode) {
    elements.forEach(function (view) {
      view.classList.toggle('sml-mode-table', mode === 'table');
      view.classList.toggle('sml-mode-list', mode !== 'table');
    });
    modeButtons.forEach(function (button) {
      smlPress(button, button.dataset.mode === mode);
    });
    sessionStorage.setItem(SML_MODE_KEY, mode);
  }

  views.forEach(function (data) {
    var view = smlById(data.id);
    if (!view || !data.series.length || !data.features.length) {
      return;
    }
    elements.push(view);
    data.features.forEach(function (feature) {
      listIds.add(feature.id);
      Object.values(feature.panels).forEach(function (id) {
        listIds.add(id);
      });
    });

    var modes = smlButtonBar('Layout');
    modes.className = 'sml-view-switch';
    [['table', 'Table'], ['list', 'List']].forEach(function (mode) {
      var button = smlButton(mode[1], function () {
        setMode(mode[0]);
      });
      button.dataset.mode = mode[0];
      modeButtons.push(button);
      modes.appendChild(button);
    });

    var matrix = document.createElement('div');
    matrix.className = 'sml-matrix';
    var bar = smlButtonBar('Series');
    var body = document.createElement('div');
    matrix.append(bar, body);

    var buttons = data.series.map(function (series) {
      var button = smlButton(series.name, function () {
        smlSelectSeries(series.name);
      });
      bar.appendChild(button);
      return button;
    });

    function render(name) {
      var index = Math.max(0, data.series.findIndex(function (s) { return s.name === name; }));
      var series = data.series[index];
      buttons.forEach(function (button, i) {
        smlPress(button, i === index);
      });

      var numbers = new Map();
      function marks(list) {
        var result = list.filter(function (number) {
          return data.notes[number];
        }).map(function (number) {
          if (!numbers.has(number)) {
            numbers.set(number, numbers.size + 1);
          }
          return numbers.get(number);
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
        link.href = '#' + encodeURIComponent(device.id);
        link.textContent = device.name;
        th.appendChild(link);
        head.appendChild(th);
      });

      var tbody = table.createTBody();
      data.features.forEach(function (feature) {
        var row = tbody.insertRow();
        var name = document.createElement('th');
        name.scope = 'row';
        name.textContent = feature.name;
        var mark = marks(feature.notes);
        if (mark) {
          name.appendChild(mark);
        }
        feature.details.forEach(function (detail) {
          var source = smlById(detail.id);
          if (!source) {
            return;
          }
          var line = document.createElement('div');
          line.className = 'sml-matrix-detail';
          line.append.apply(line, smlCopyContent(source));
          name.appendChild(line);
        });
        row.appendChild(name);

        series.devices.forEach(function (device) {
          var cell = row.insertCell();
          var status = feature.status[device.name];
          var symbol = status ? STATUS[status][0] : '\u2013';
          var label = status ? STATUS[status][1] : 'Not supported';
          cell.className = 'sml-cell-' + (status || 'none');
          cell.title = feature.name + ' on ' + device.name + ': ' + label;
          cell.append(symbol, smlHidden(' ' + label));
          var cellMark = status && marks(feature.device_notes[device.name] || []);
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
      numbers.forEach(function (n, number) {
        var source = smlById(data.notes[number].id);
        var note = document.createElement('p');
        note.className = 'sml-note';
        var noteMark = document.createElement('span');
        noteMark.className = 'sml-mark';
        noteMark.append(smlHidden('['), String(n), smlHidden(']'));
        note.append(noteMark, ' ');
        if (source) {
          note.append.apply(note, smlCopyContent(source));
        } else {
          note.append(data.notes[number].text);
        }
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

  if (elements.length) {
    setMode(sessionStorage.getItem(SML_MODE_KEY) || 'table');
  }

  /* Links to a feature, for example from the device summaries, need the list visible */
  document.addEventListener('click', function (e) {
    var link = e.target.closest('a[href^="#"]');
    if (link && listIds.has(decodeURIComponent(link.hash.slice(1)))) {
      setMode('list');
    }
  }, true);
}

/* Device links open the device summary in a popup instead of jumping to it. */
function initSmlDevicePopup(views) {
  var dialog = document.createElement('dialog');
  var cards = new Set();
  views.forEach(function (data) {
    data.series.forEach(function (series) {
      series.devices.forEach(function (device) {
        cards.add(device.id);
      });
    });
  });
  if (!cards.size || typeof dialog.showModal !== 'function') {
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
    var link = e.target.closest('a[href^="#"]');
    var id = link && decodeURIComponent(link.hash.slice(1));
    var card = id && cards.has(id) && smlById(id);
    if (!card || dialog.contains(link)) {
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
function smlShowGrid(entries, grid) {
  entries.forEach(function (entry) {
    var on = entry.grid === grid;
    entry.grid.hidden = !on;
    smlPress(entry.button, on);
  });
}

function initSmlDeviceSections(views) {
  var sections = new Map();

  views.forEach(function (data) {
    var title = smlById(data.devices_title);
    if (!title) {
      return;
    }
    var bar = smlButtonBar('Series', 'sml-devices-buttons');
    var entries = [];

    data.series.forEach(function (series) {
      var heading = smlById(series.heading);
      var grid = smlById(series.grid);
      if (!heading || !grid) {
        return;
      }
      var button = smlButton(series.name, function () {
        if (button.classList.contains('selected')) {
          grid.hidden = true;
          smlPress(button, false);
        } else {
          smlShowGrid(entries, grid);
        }
      });
      button.setAttribute('aria-controls', grid.id);
      heading.hidden = true;
      grid.hidden = true;
      entries.push({ button: button, grid: grid });
      series.devices.forEach(function (device) {
        sections.set(device.id, { entries: entries, grid: grid });
      });
      bar.appendChild(button);
    });

    if (entries.length) {
      title.after(bar);
    }
  });

  function openTarget() {
    var id = location.hash && decodeURIComponent(location.hash.slice(1));
    var section = id && sections.get(id);
    var target = section && smlById(id);
    if (target && target.closest('[hidden]')) {
      smlShowGrid(section.entries, section.grid);
      target.scrollIntoView();
    }
  }
  if (sections.size) {
    window.addEventListener('hashchange', openTarget);
    openTarget();
  }
}

document.addEventListener('DOMContentLoaded', function () {
  var views = smlViews();
  if (!views.length) {
    return;
  }
  initSmlDeviceSections(views);
  initSmlSeriesButtons(views);
  initSmlMatrices(views);
  initSmlDevicePopup(views);
});
