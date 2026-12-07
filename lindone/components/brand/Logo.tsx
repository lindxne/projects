import { cx } from "@/lib/utils/format";

const LETTERS = "lindone".split("");

/** Produce-van "lindone" wordmark: heavy green letters with an outer yellow outline. */
export function Logo({ className, animate = false }: { className?: string; animate?: boolean }) {
  return (
    <span role="img" aria-label="lindone" className={cx("logo-mark", animate && "logo-pop", className)}>
      <span className="logo-word" aria-hidden="true">
        {LETTERS.map((letter, index) => (
          <span key={index}>{letter}</span>
        ))}
      </span>
    </span>
  );
}
