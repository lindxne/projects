import { cx } from "@/lib/utils/format";

const LETTERS = "lindone".split("");

/** Fruit piled on top of the wordmark, like the load of a produce van. */
function Cargo() {
  return (
    <svg viewBox="0 0 160 44" className="logo-cargo" aria-hidden="true">
      {/* banana */}
      <path d="M8 34c10 6 26 5 34-6-9 4-21 5-32 1z" fill="#f4c430" stroke="#c99a10" strokeWidth="1.5" strokeLinejoin="round" />
      {/* apple */}
      <circle cx="44" cy="28" r="13" fill="#e2412f" />
      <path d="M44 15c0-4 1-6 3-8" stroke="#5b3a1e" strokeWidth="2" strokeLinecap="round" fill="none" />
      <path d="M46 12c4-4 9-3 10-1-4 3-7 3-10 1z" fill="#3f8f3a" />
      {/* orange */}
      <circle cx="72" cy="26" r="15" fill="#f39a1e" />
      <circle cx="72" cy="12.5" r="1.6" fill="#7a9a2e" />
      <path d="M73 12c3-5 9-6 12-4-3 4-8 5-12 4z" fill="#3f8f3a" />
      {/* watermelon slice */}
      <path d="M86 30a17 17 0 0 0 34 0z" fill="#3f8f3a" />
      <path d="M89 30a14 14 0 0 0 28 0z" fill="#ef4b5f" />
      <circle cx="97" cy="34" r="1.2" fill="#2b1a12" />
      <circle cx="103" cy="37" r="1.2" fill="#2b1a12" />
      <circle cx="109" cy="34" r="1.2" fill="#2b1a12" />
      {/* pear */}
      <path d="M134 10c5 0 6 6 6 9 5 3 8 8 8 13a14 12 0 0 1-28 0c0-5 3-10 8-13 0-3 1-9 6-9z" fill="#9ccc3c" />
      <path d="M134 10c0-3 1-5 3-7" stroke="#5b3a1e" strokeWidth="2" strokeLinecap="round" fill="none" />
      {/* grapes */}
      <g fill="#7b3fa0">
        <circle cx="150" cy="34" r="4" />
        <circle cx="156" cy="31" r="4" />
        <circle cx="154" cy="38" r="4" />
      </g>
    </svg>
  );
}

/** Produce-van "lindone" wordmark: heavy flat green letters with fruit loaded on top. */
export function Logo({ className, animate = false }: { className?: string; animate?: boolean }) {
  return (
    <span role="img" aria-label="lindone" className={cx("logo-mark", animate && "logo-pop", className)}>
      <Cargo />
      <span className="logo-word" aria-hidden="true">
        {LETTERS.map((letter, index) => (
          <span key={index}>{letter}</span>
        ))}
      </span>
    </span>
  );
}
