-- Replace ALL occurrences of the zero UUID with your confirmed Supabase user UUID.
-- Vocab 1.5.0 · 개인용. 기존 테이블과 Sites 원본은 변경하지 않습니다.
begin;
do $$
begin
 if not exists(select 1 from auth.users where id='00000000-0000-0000-0000-000000000000' and email_confirmed_at is not null) then
   raise exception 'Check the Vocab user UID and confirm the email first';
 end if;
end $$;
create table if not exists public.vocab_backups (
 id uuid primary key default gen_random_uuid(),
 owner uuid not null default auth.uid() references auth.users(id) on delete cascade,
 device text not null check(length(device) between 1 and 64),
 label text not null check(length(label) between 1 and 32),
 kind text not null check(kind in ('auto','manual','before','sites','seed')),
 created_at timestamptz not null default clock_timestamp(),
 stars int not null check(stars>=0),
 cards int not null check(cards>=0),
 payload jsonb not null check(jsonb_typeof(payload)='object')
);
create index if not exists vocab_recent on public.vocab_backups(owner,device,kind,created_at desc);
create table if not exists public.vocab_library(
 owner uuid not null default auth.uid() references auth.users(id) on delete cascade,
 edition text not null,
 archive text not null,
 primary key(owner,edition)
);
alter table public.vocab_backups enable row level security;
alter table public.vocab_library enable row level security;
revoke all on public.vocab_backups,public.vocab_library from public,anon,authenticated;
grant select on public.vocab_backups,public.vocab_library to authenticated;
grant insert(device,label,kind,stars,cards,payload) on public.vocab_backups to authenticated;
grant insert(edition,archive) on public.vocab_library to authenticated;
do $$
declare t text;
begin
 foreach t in array array['vocab_backups','vocab_library'] loop
 execute format('drop policy if exists vocab_self on public.%I',t);
 execute format('create policy vocab_self on public.%I for all to authenticated using (owner=(select auth.uid()) and owner=%L::uuid) with check (owner=(select auth.uid()) and owner=%L::uuid)',t,'00000000-0000-0000-0000-000000000000','00000000-0000-0000-0000-000000000000');
 end loop;
end $$;
create or replace function public.vocab_keep_recent() returns trigger
language plpgsql security definer set search_path='' as $$
begin
 if new.kind='seed' then return new; end if;
 delete from public.vocab_backups where id in (
 select id from public.vocab_backups where owner=new.owner and device=new.device and kind=new.kind
 order by created_at desc,id desc offset case new.kind when 'manual' then 10 when 'auto' then 5 else 3 end);
 return new;
end $$;
revoke all on function public.vocab_keep_recent() from public,anon,authenticated;
drop trigger if exists vocab_limit on public.vocab_backups;
create trigger vocab_limit after insert on public.vocab_backups for each row execute function public.vocab_keep_recent();
notify pgrst, 'reload schema';
commit;
