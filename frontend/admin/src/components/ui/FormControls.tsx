interface TextFieldProps {
  id: string;
  label: string;
  value: string;
  onChange: (value: string) => void;
  error: string | undefined;
  type?: "text" | "search" | "url" | "tel";
  inputMode?: "text" | "decimal" | "numeric" | "search" | "url";
  autoComplete?: string;
  maxLength?: number;
  placeholder?: string | undefined;
  hint?: string | undefined;
  disabled?: boolean;
  optional?: boolean;
}

export function TextField({
  id,
  label,
  value,
  onChange,
  error,
  type = "text",
  inputMode,
  autoComplete,
  maxLength,
  placeholder,
  hint,
  disabled = false,
  optional = false,
}: TextFieldProps) {
  const hintId = hint === undefined ? undefined : `${id}-hint`;
  const errorId = error === undefined ? undefined : `${id}-error`;
  const describedBy = [errorId, hintId].filter((identifier) => identifier !== undefined).join(" ");

  return (
    <div className="space-y-1.5">
      <label htmlFor={id} className="block text-sm font-medium text-slate-800">
        {label}
        {optional && <span className="ml-1 text-xs font-normal text-slate-500">(optional)</span>}
      </label>
      <input
        id={id}
        name={id}
        type={type}
        value={value}
        onChange={(event) => {
          onChange(event.target.value);
        }}
        inputMode={inputMode}
        autoComplete={autoComplete}
        maxLength={maxLength}
        placeholder={placeholder}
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

interface TextAreaFieldProps {
  id: string;
  label: string;
  value: string;
  onChange: (value: string) => void;
  error: string | undefined;
  rows?: number;
  maxLength?: number;
  placeholder?: string | undefined;
  hint?: string | undefined;
  disabled?: boolean;
  optional?: boolean;
}

export function TextAreaField({
  id,
  label,
  value,
  onChange,
  error,
  rows = 5,
  maxLength,
  placeholder,
  hint,
  disabled = false,
  optional = false,
}: TextAreaFieldProps) {
  const hintId = hint === undefined ? undefined : `${id}-hint`;
  const errorId = error === undefined ? undefined : `${id}-error`;
  const describedBy = [errorId, hintId].filter((identifier) => identifier !== undefined).join(" ");

  return (
    <div className="space-y-1.5">
      <label htmlFor={id} className="block text-sm font-medium text-slate-800">
        {label}
        {optional && <span className="ml-1 text-xs font-normal text-slate-500">(optional)</span>}
      </label>
      <textarea
        id={id}
        name={id}
        value={value}
        onChange={(event) => {
          onChange(event.target.value);
        }}
        rows={rows}
        maxLength={maxLength}
        placeholder={placeholder}
        disabled={disabled}
        aria-invalid={error !== undefined}
        aria-describedby={describedBy.length > 0 ? describedBy : undefined}
        className={`block w-full rounded-xl border px-3.5 py-2.5 text-sm leading-6 text-slate-900 shadow-sm transition-colors placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:cursor-not-allowed disabled:bg-slate-100 disabled:text-slate-500 ${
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

export interface SelectOption {
  value: string;
  label: string;
}

interface SelectFieldProps {
  id: string;
  label: string;
  value: string;
  onChange: (value: string) => void;
  options: readonly SelectOption[];
  error: string | undefined;
  hint?: string | undefined;
  disabled?: boolean;
}

export function SelectField({
  id,
  label,
  value,
  onChange,
  options,
  error,
  hint,
  disabled = false,
}: SelectFieldProps) {
  const hintId = hint === undefined ? undefined : `${id}-hint`;
  const errorId = error === undefined ? undefined : `${id}-error`;
  const describedBy = [errorId, hintId].filter((identifier) => identifier !== undefined).join(" ");

  return (
    <div className="space-y-1.5">
      <label htmlFor={id} className="block text-sm font-medium text-slate-800">
        {label}
      </label>
      <select
        id={id}
        name={id}
        value={value}
        onChange={(event) => {
          onChange(event.target.value);
        }}
        disabled={disabled}
        aria-invalid={error !== undefined}
        aria-describedby={describedBy.length > 0 ? describedBy : undefined}
        className={`block w-full rounded-xl border px-3.5 py-2.5 text-sm text-slate-900 shadow-sm transition-colors focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:cursor-not-allowed disabled:bg-slate-100 disabled:text-slate-500 ${
          error === undefined ? "border-slate-300 bg-white" : "border-rose-500 bg-rose-50/40"
        }`}
      >
        {options.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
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

interface CheckboxFieldProps {
  id: string;
  label: string;
  checked: boolean;
  onChange: (checked: boolean) => void;
  hint?: string | undefined;
  disabled?: boolean;
}

export function CheckboxField({
  id,
  label,
  checked,
  onChange,
  hint,
  disabled = false,
}: CheckboxFieldProps) {
  const hintId = hint === undefined ? undefined : `${id}-hint`;

  return (
    <div className="space-y-1.5">
      <div className="flex items-start gap-3">
        <input
          id={id}
          name={id}
          type="checkbox"
          checked={checked}
          onChange={(event) => {
            onChange(event.target.checked);
          }}
          disabled={disabled}
          aria-describedby={hintId}
          className="mt-0.5 size-4 rounded border-slate-300 text-brand-600 focus:ring-brand-500"
        />
        <label htmlFor={id} className="text-sm font-medium text-slate-800">
          {label}
        </label>
      </div>
      {hint !== undefined && (
        <p id={hintId} className="pl-7 text-xs leading-5 text-slate-500">
          {hint}
        </p>
      )}
    </div>
  );
}
