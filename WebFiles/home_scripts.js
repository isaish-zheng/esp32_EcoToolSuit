/**
 * Immediately Invoked Function Expression, IIFE
 */
(function () {
  "use strict";

  /**
   * Bind card events
   */
  function bindCardEvents() {
    let cards = document.querySelectorAll(".card");

    cards.forEach(function (card) {
      card.addEventListener("click", function (e) {
        const status = this.dataset.status;
        const url = this.dataset.url;
        const title = this.dataset.title;

        if (status === "pending") {
          alert('⏳ "' + title + '" 功能正在开发，敬请期待！');
          e.preventDefault();
          return;
        }

        if (url && url !== "#") {
          window.location.href = url;
          // Opne new page when clicking card
          // window.open(url, '_blank');
        }
      });
    });
  }

  /**
   * Initialize
   */
  function init() {
    bindCardEvents();
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", init);
  } else {
    init();
  }
})();
