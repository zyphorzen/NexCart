interface AuthFormFieldProps {
  id: string;
  label: string;
  type: "text" | "email" | "password" | "tel";
  value: string;
  onChange: (value: string) => void;
  autoComplete: string;
  required: boolean;
  disabled: boolean;
  error: string | undefined;
  hint: string | undefined;
}

export function AuthFormField({
  id,
  label,
  type,
  value,
  onChange,
  autoComplete,
  required,
  disabled,
  error,
  hint,
}: AuthFormFieldProps) {
  const hintId = hint === undefined ? undefined : `${id}-hint`;
  const errorId = error === undefined ? undefined : `${id}-error`;
  const describedBy = [errorId, hintId].filter((identifier) => identifier !== undefined).join(" ");

  return (
    <div className="space-y-1.5">
      <label htmlFor={id} className="block text-sm font-medium text-slate-800">
        {label}
        {!required && <span className="ml-1 text-xs font-normal text-slate-500">(optional)</span>}
      </label>
      <input
        id={id}
        name={id}
        type={type}
        value={value}
        onChange={(event) => {
          onChange(event.target.value);
        }}
        autoComplete={autoComplete}
        required={required}
        disabled={disabled}
        aria-invalid={error !== undefined}
        aria-describedby={describedBy.length > 0 ? describedBy : undefined}
        className={`block w-full rounded-xl border px-3.5 py-2.5 text-sm text-slate-900 shadow-sm transition-colors placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:cursor-not-allowed disabled:bg-slate-100 disabled:text-slate-500 ${
          error === undefined ? "border-slate-300 bg-white" : "border-rose-500 bg-rose-50/40"
        }`}
      />
      {error !== undefined && (
        <p id={errorId} className="text-sm text-rose-700">
          {error}
        </p>
      )}
      {hint !== undefined && (
        <p id={hintId} className="text-xs leading-5 text-slate-500">
          {hint}
        </p>
      )}
    </div>
  );
}
